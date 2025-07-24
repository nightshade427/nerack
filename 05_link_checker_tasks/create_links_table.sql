CREATE TABLE IF NOT EXISTS links (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  url TEXT NOT NULL UNIQUE,
  status TEXT NOT NULL DEFAULT 'checking' CHECK(status IN ('checking', 'ok', 'broken')),
  checked_at TEXT
);
