CREATE TABLE IF NOT EXISTS accounts (
    role TEXT PRIMARY KEY,
    password_hash TEXT NOT NULL,
    updated_at INTEGER NOT NULL
);
