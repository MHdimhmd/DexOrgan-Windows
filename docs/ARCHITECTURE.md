# Architecture
- **dexorgan_platform**: desktop path (SHGetKnownFolderPath FOLDERID_Desktop, OneDrive-aware), app data dir, hidden/system/reparse checks, atomic no-replace rename (MoveFileExW w/o REPLACE_EXISTING; Linux renameat2 RENAME_NOREPLACE / link fallback).
- **dexorgan_core**: `CategoryRules` (8 default categories, keyword-then-extension rules), `scanDesktop` (top-level, read-only), `buildPlan`/`Plan` (preview, serializable, unapproved by default), `moveFileUnique` (Mover), `History` (SQLite WAL, operations + moves tables), `applyPlan` / `undoOperation` / `recoverPending`.
- **dexorgan-cli**: thin front end; preview saves plan to data dir, apply needs `--approve`. Recovery runs at every startup.
