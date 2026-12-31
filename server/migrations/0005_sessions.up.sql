CREATE TABLE IF NOT EXISTS sessions (
    token TEXT PRIMARY KEY,
    username TEXT NOT NULL,
    role TEXT NOT NULL,
    client_name TEXT NOT NULL,
    expires_at INTEGER NOT NULL
);
