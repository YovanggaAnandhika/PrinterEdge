use super::services::UsbServiceImpl;
use crate::app::infra::transport::pb::usb::usb_service_server::UsbService;
use crate::app::infra::transport::pb::usb::{
    AttachRequest, AttachResponse, DetachRequest, DetachResponse, UsbPacket,
};
use crate::app::services::auth::model::Role;
use crate::app::services::auth::services::AuthServiceImpl;
use std::pin::Pin;
use tokio::io::{AsyncReadExt, AsyncWriteExt};
use tokio::net::TcpStream;
use tokio::sync::mpsc;
use tokio_stream::wrappers::ReceiverStream;
use tokio_stream::{Stream, StreamExt};
use tonic::{Request, Response, Status, Streaming};
use tracing::{info, warn};

pub struct UsbGrpc {
    pub auth: AuthServiceImpl,
    pub service: UsbServiceImpl,
}

#[tonic::async_trait]
impl UsbService for UsbGrpc {
    type TunnelStreamStream = Pin<Box<dyn Stream<Item = Result<UsbPacket, Status>> + Send>>;

    async fn attach(&self, req: Request<AttachRequest>) -> Result<Response<AttachResponse>, Status> {
        let session = self.auth.authorize(req.metadata(), Role::User).await?;
        let body = req.into_inner();
        let client_name = if body.client_name.trim().is_empty() {
            session.client_name
        } else {
            body.client_name
        };

        let res = self.service.attach(&body.printer_id, &client_name).await;
        Ok(Response::new(AttachResponse {
            ok: res.ok,
            bus_id: res.bus_id,
            usbip_port: res.usbip_port,
            lease_seconds: res.lease_seconds,
            message: res.message,
        }))
    }

    async fn detach(&self, req: Request<DetachRequest>) -> Result<Response<DetachResponse>, Status> {
        let session = self.auth.authorize(req.metadata(), Role::User).await?;
        let body = req.into_inner();
        self.service
            .detach(&body.printer_id, &session.client_name)
            .await
            .map_err(Status::failed_precondition)?;
        Ok(Response::new(DetachResponse { ok: true }))
    }

    async fn tunnel_stream(
        &self,
        req: Request<Streaming<UsbPacket>>,
    ) -> Result<Response<Self::TunnelStreamStream>, Status> {
        let session = self.auth.authorize(req.metadata(), Role::User).await?;
        let mut inbound = req.into_inner();

        let tcp = TcpStream::connect("127.0.0.1:3240").await.map_err(|e| {
            Status::unavailable(format!("local usbipd (127.0.0.1:3240) unavailable: {e}"))
        })?;
        let _ = tcp.set_nodelay(true);
        info!("USB/IP gRPC tunnel opened for client '{}'", session.client_name);

        let (mut tcp_read, mut tcp_write) = tcp.into_split();
        let (tx, rx) = mpsc::channel(64);
        let tx_ack = tx.clone();

        tokio::spawn(async move {
            let mut buf = vec![0u8; 16 * 1024];
            loop {
                match tcp_read.read(&mut buf).await {
                    Ok(0) => break,
                    Ok(n) => {
                        let pkt = UsbPacket {
                            printer_id: String::new(),
                            payload: buf[..n].to_vec(),
                            keepalive: false,
                        };
                        if tx.send(Ok(pkt)).await.is_err() {
                            break;
                        }
                    }
                    Err(e) => {
                        warn!("usbipd tcp read error: {e}");
                        break;
                    }
                }
            }
        });

        let service = self.service.clone();
        let client_name = session.client_name.clone();
        tokio::spawn(async move {
            while let Some(res) = inbound.next().await {
                match res {
                    Ok(pkt) => {
                        if !pkt.printer_id.is_empty() {
                            service.extend_lease(&pkt.printer_id, &client_name).await;
                        }
                        if pkt.keepalive {
                            let ack = UsbPacket {
                                printer_id: pkt.printer_id,
                                payload: Vec::new(),
                                keepalive: true,
                            };
                            if tx_ack.send(Ok(ack)).await.is_err() {
                                break;
                            }
                        } else if !pkt.payload.is_empty() {
                            if let Err(e) = tcp_write.write_all(&pkt.payload).await {
                                warn!("usbipd tcp write error: {e}");
                                break;
                            }
                        }
                    }
                    Err(e) => {
                        warn!("usb tunnel inbound error: {e}");
                        break;
                    }
                }
            }
            let _ = tcp_write.shutdown().await;
        });

        Ok(Response::new(Box::pin(ReceiverStream::new(rx))))
    }
}
