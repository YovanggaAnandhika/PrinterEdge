CREATE TABLE IF NOT EXISTS settings (
    id INTEGER PRIMARY KEY CHECK (id = 1),
    server_name TEXT NOT NULL,
    idle_release_seconds INTEGER NOT NULL DEFAULT 60
);
