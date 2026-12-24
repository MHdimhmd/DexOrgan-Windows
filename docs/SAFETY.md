# Safety rules (enforced in code, covered by tests)
- Skipped: hidden/system files, desktop.ini, thumbs.db, Office `~$` lock files, symlinks/reparse points (incl. OneDrive placeholders), all folders.
- Never moved: .exe .msi .dll .sys .bat .cmd .ps1 .com .scr (+ .vbs .js .wsf .reg .cpl .msix …). Shortcuts .lnk/.url only with `--shortcuts`. Unknown/extensionless files never moved.
- Never overwrite: unique `name (n).ext`, atomic no-replace rename; cross-volume = copy (no-overwrite) → verify size → delete source; on failure the copy is removed and the source kept.
- Existing folders never moved/altered; only missing category folders are created; a file occupying a folder path aborts that move.
- Apply refuses unapproved plans and re-validates each source (exists, regular, same size+mtime, destination inside root).
- Journal: pending row committed (synchronous=FULL) before the move, done row after. Startup recovery: dest-only → done, otherwise failed.
- Undo restores to the original path, uniquely renamed if occupied, marks rows reverted.
