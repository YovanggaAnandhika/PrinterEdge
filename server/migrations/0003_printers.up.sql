CREATE TABLE IF NOT EXISTS printers (
    printer_id TEXT PRIMARY KEY,
    alias TEXT NOT NULL DEFAULT '',
    mode TEXT NOT NULL DEFAULT 'virtual_usb'
);
