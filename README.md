# DexOrgan (XEVR) — Stage 1 core engine
Safe Windows desktop organizer core: scan → preview plan → approved apply → SQLite history → undo. No UI yet.

Build (Windows, VS 2022): `build.bat` or `cmake --preset windows-x64-release && cmake --build --preset windows-x64-release && ctest --preset windows-x64-release`
Build (Linux dev/tests): `cmake --preset linux-dev && cmake --build build/linux-dev && ctest --preset linux-dev`

CLI: `dexorgan-cli scan | preview [--shortcuts] | apply --approve | undo [--op ID] | history`
Files go to `Desktop\Folders\<Category>\<Sub>\`. Env overrides: `DEXORGAN_DESKTOP`, `DEXORGAN_DATA` (default `%LOCALAPPDATA%\XEVR\DexOrgan`).
Windows build status: CI workflow provided; not yet verified on Windows. See docs/ARCHITECTURE.md, docs/SAFETY.md.
