use super::model::PrinterDto;
use super::services::PrinterServiceImpl;
use crate::app::infra::config::PrinterMode;
use crate::app::infra::device::EventKind;
use crate::app::infra::transport::pb::printer::printer_service_server::PrinterService;
use crate::app::infra::transport::pb::printer::{
    DownloadPdfRequest, DownloadPdfResponse, EventKind as PbEventKind, HardwareStatusRequest,
    HardwareStatusResponse, ListPdfOutputsRequest, ListPdfOutputsResponse, ListPrintersRequest,
    ListPrintersResponse, PdfOutputInfo, PrintChunk, PrintStatus, PrinterEvent, PrinterInfo,
    PrinterMode as PbPrinterMode, WatchRequest,
};
use crate::app::services::auth::model::Role;
use crate::app::services::auth::services::AuthServiceImpl;
use std::pin::Pin;
use tokio::sync::mpsc;
use tokio_stream::wrappers::ReceiverStream;
use tokio_stream::{Stream, StreamExt};
use tonic::{Request, Response, Status, Streaming};

pub struct PrinterGrpc {
    pub auth: AuthServiceImpl,
    pub service: PrinterServiceImpl,
}

#[tonic::async_trait]
impl PrinterService for PrinterGrpc {
    type WatchStreamStream = Pin<Box<dyn Stream<Item = Result<PrinterEvent, Status>> + Send>>;
    type PrintStreamStream = Pin<Box<dyn Stream<Item = Result<PrintStatus, Status>> + Send>>;

    async fn list_printers(
        &self,
        req: Request<ListPrintersRequest>,
    ) -> Result<Response<ListPrintersResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let printers = self.service.list().await.into_iter().map(to_pb).collect();
        Ok(Response::new(ListPrintersResponse { printers }))
    }

    async fn watch_stream(
        &self,
        req: Request<WatchRequest>,
    ) -> Result<Response<Self::WatchStreamStream>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let mut events = self.service.watch();
        let (tx, rx) = mpsc::channel(64);

        tokio::spawn(async move {
            while let Some(ev) = events.recv().await {
                let kind = match ev.kind {
                    EventKind::Connected => PbEventKind::Connected as i32,
                    EventKind::Disconnected => PbEventKind::Disconnected as i32,
                    EventKind::Updated => PbEventKind::Updated as i32,
                };
                let pb = PrinterEvent {
                    kind,
                    printer: Some(to_pb(ev.printer)),
                };
                if tx.send(Ok(pb)).await.is_err() {
                    break;
                }
            }
        });

        Ok(Response::new(Box::pin(ReceiverStream::new(rx))))
    }

    async fn print_stream(
        &self,
        req: Request<Streaming<PrintChunk>>,
    ) -> Result<Response<Self::PrintStreamStream>, Status> {
        let session = self.auth.authorize(req.metadata(), Role::User).await?;
        let mut inbound = req.into_inner();
        let service = self.service.clone();
        let (tx, rx) = mpsc::channel(32);

        tokio::spawn(async move {
            let mut total_written: u64 = 0;
            let mut last_printer_id = String::new();
            let mut final_status = "ok".to_string();
            let mut job_buf: Vec<u8> = Vec::new();

            while let Some(chunk_res) = inbound.next().await {
                let chunk = match chunk_res {
                    Ok(c) => c,
                    Err(e) => {
                        final_status = "stream_error".to_string();
                        let _ = tx.send(Err(e)).await;
                        break;
                    }
                };
                if !chunk.printer_id.is_empty() {
                    last_printer_id = chunk.printer_id.clone();
                }
                job_buf.extend_from_slice(&chunk.data);
                if chunk.eof {
                    break;
                }
            }

            if !last_printer_id.is_empty() && !job_buf.is_empty() {
                let len = job_buf.len() as u64;
                match service.write_chunk(&last_printer_id, job_buf).await {
                    Ok(reply) => {
                        total_written = len;
                        let _ = tx
                            .send(Ok(PrintStatus {
                                printer_id: last_printer_id.clone(),
                                bytes_written: total_written,
                                device_reply: reply,
                                done: true,
                                error: String::new(),
                            }))
                            .await;
                    }
                    Err(err) => {
                        final_status = format!("error: {err}");
                        let _ = tx
                            .send(Ok(PrintStatus {
                                printer_id: last_printer_id.clone(),
                                bytes_written: total_written,
                                device_reply: Vec::new(),
                                done: true,
                                error: err,
                            }))
                            .await;
                    }
                }
            }

            if !last_printer_id.is_empty() {
                service
                    .record_log(&last_printer_id, &session.client_name, total_written, &final_status)
                    .await;
            }
        });

        Ok(Response::new(Box::pin(ReceiverStream::new(rx))))
    }

    async fn list_pdf_outputs(
        &self,
        req: Request<ListPdfOutputsRequest>,
    ) -> Result<Response<ListPdfOutputsResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let files = self
            .service
            .list_pdf_outputs()
            .into_iter()
            .map(|f| PdfOutputInfo {
                filename: f.filename,
                size_bytes: f.size_bytes,
                modified_unix: f.modified_unix,
            })
            .collect();
        Ok(Response::new(ListPdfOutputsResponse { files }))
    }

    async fn download_pdf(
        &self,
        req: Request<DownloadPdfRequest>,
    ) -> Result<Response<DownloadPdfResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let filename = req.into_inner().filename;
        let data = self
            .service
            .read_pdf_output(&filename)
            .map_err(Status::invalid_argument)?;
        Ok(Response::new(DownloadPdfResponse { data }))
    }

    async fn get_hardware_status(
        &self,
        req: Request<HardwareStatusRequest>,
    ) -> Result<Response<HardwareStatusResponse>, Status> {
        self.auth.authorize(req.metadata(), Role::User).await?;
        let printer_id = req.into_inner().printer_id;
        let st = self
            .service
            .hardware_status(&printer_id)
            .await
            .map_err(Status::not_found)?;
        Ok(Response::new(HardwareStatusResponse {
            online: st.online,
            paper_out: st.paper_out,
            error: st.error,
            summary: st.summary,
        }))
    }
}

fn to_pb(dto: PrinterDto) -> PrinterInfo {
    let p = dto.device;
    PrinterInfo {
        id: p.id,
        vendor_id: p.vendor_id as u32,
        product_id: p.product_id as u32,
        serial: p.serial,
        manufacturer: p.manufacturer,
        product: p.product,
        alias: dto.alias,
        bus_id: p.bus_id,
        mode: match dto.mode {
            PrinterMode::VirtualUsb => PbPrinterMode::VirtualUsb as i32,
            PrinterMode::Network => PbPrinterMode::Network as i32,
        },
        locked: p.locked_by.is_some(),
        locked_by: p.locked_by.unwrap_or_default(),
        raw_port: p.raw_port as u32,
    }
}
