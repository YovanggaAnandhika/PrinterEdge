use super::model::PrintJob;
use super::repositories::JobRepository;
use crate::app::infra::device::{spool, UsbRegistry};
use crate::app::infra::protocol::render::detect_format;
use crate::app::services::logs::services::LogServiceImpl;
use std::collections::HashMap;
use std::sync::Arc;
use tokio::sync::{broadcast, Mutex, RwLock};

#[derive(Clone)]
pub struct JobServiceImpl {
    repo: JobRepository,
    registry: UsbRegistry,
    logs: LogServiceImpl,
    events: broadcast::Sender<PrintJob>,
    printer_locks: Arc<RwLock<HashMap<String, Arc<Mutex<()>>>>>,
}

impl JobServiceImpl {
    pub fn new(repo: JobRepository, registry: UsbRegistry, logs: LogServiceImpl) -> Self {
        let (events, _) = broadcast::channel(128);
        Self {
            repo,
            registry,
            logs,
            events,
            printer_locks: Arc::new(RwLock::new(HashMap::new())),
        }
    }

    pub fn subscribe(&self) -> broadcast::Receiver<PrintJob> {
        self.events.subscribe()
    }

    pub async fn list(&self, printer_id: &str, limit: u32) -> Vec<PrintJob> {
        self.repo.list(printer_id, limit).await
    }

    pub async fn submit_and_run(
        &self,
        printer_id: &str,
        client_name: &str,
        data: Vec<u8>,
    ) -> Result<(PrintJob, Vec<u8>), String> {
        let fmt = detect_format(&data);
        let title = format!("Print {} ({} B)", fmt.as_str(), data.len());
        let job = self
            .repo
            .create(printer_id, client_name, &title, fmt.as_str(), &data)
            .await?;
        let _ = self.events.send(job.clone());

        self.execute_job(job, data).await
    }

    pub async fn retry(&self, job_id: i64) -> Result<String, String> {
        let job = self
            .repo
            .get(job_id)
            .await
            .ok_or_else(|| "job not found".to_string())?;
        let payload = self
            .repo
            .get_payload(job_id)
            .await
            .ok_or_else(|| "job payload unavailable".to_string())?;
        if payload.is_empty() {
            return Err("job payload empty".to_string());
        }

        let queued = self
            .repo
            .update_status(job.id, "queued", "")
            .await
            .unwrap_or(job);
        let _ = self.events.send(queued.clone());

        let svc = self.clone();
        tokio::spawn(async move {
            let _ = svc.execute_job(queued, payload).await;
        });

        Ok("Job dikirim ulang ke antrian".to_string())
    }

    pub async fn cancel(&self, job_id: i64) -> Result<String, String> {
        let job = self
            .repo
            .get(job_id)
            .await
            .ok_or_else(|| "job not found".to_string())?;
        if job.status == "completed" {
            return Err("job sudah selesai".to_string());
        }
        if let Some(updated) = self.repo.update_status(job_id, "cancelled", "Dibatalkan pengguna").await {
            let _ = self.events.send(updated);
        }
        Ok("Job dibatalkan".to_string())
    }

    pub async fn clear_completed(&self, printer_id: &str) -> u64 {
        self.repo.clear_completed(printer_id).await
    }

    async fn execute_job(&self, job: PrintJob, data: Vec<u8>) -> Result<(PrintJob, Vec<u8>), String> {
        let lock = self.printer_lock(&job.printer_id).await;
        let _guard = lock.lock().await;

        // Check if cancelled while waiting in queue
        if let Some(cur) = self.repo.get(job.id).await {
            if cur.status == "cancelled" {
                return Err("job cancelled".to_string());
            }
        }

        if let Some(printing) = self.repo.update_status(job.id, "printing", "").await {
            let _ = self.events.send(printing);
        }

        let printer = match self.registry.get(&job.printer_id).await {
            Some(p) => p,
            None => {
                let err = "printer not found".to_string();
                if let Some(failed) = self.repo.update_status(job.id, "failed", &err).await {
                    let _ = self.events.send(failed);
                }
                self.logs
                    .record(&job.printer_id, &job.client_name, 0, &format!("error: {err}"))
                    .await;
                return Err(err);
            }
        };

        let bytes_len = data.len() as u64;
        let res = tokio::task::spawn_blocking(move || spool::write_and_read(&printer, &data))
            .await
            .map_err(|e| format!("spool worker panic: {e}"))
            .and_then(|r| r);

        match res {
            Ok(reply) => {
                let completed = self
                    .repo
                    .update_status(job.id, "completed", "")
                    .await
                    .unwrap_or(job.clone());
                let _ = self.events.send(completed.clone());
                self.logs
                    .record(&job.printer_id, &job.client_name, bytes_len, "ok")
                    .await;
                Ok((completed, reply))
            }
            Err(err) => {
                if let Some(failed) = self.repo.update_status(job.id, "failed", &err).await {
                    let _ = self.events.send(failed);
                }
                self.logs
                    .record(&job.printer_id, &job.client_name, 0, &format!("error: {err}"))
                    .await;
                Err(err)
            }
        }
    }

    async fn printer_lock(&self, printer_id: &str) -> Arc<Mutex<()>> {
        if let Some(existing) = self.printer_locks.read().await.get(printer_id) {
            return existing.clone();
        }
        let mut guard = self.printer_locks.write().await;
        guard
            .entry(printer_id.to_string())
            .or_insert_with(|| Arc::new(Mutex::new(())))
            .clone()
    }
}
