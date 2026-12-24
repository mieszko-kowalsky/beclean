# BeClean

**BeClean** is a lightweight, native system cleaning, optimization, and diagnostics utility written in C++ using the **Haiku API (`BeAPI`)**. Designed as a modern successor to classic BeOS tools like *FilWip*, it understands Haiku's package management architecture, administrative states, and modern browsers running on Haiku.

## Key Features

* **100% Native Haiku Interface (`BeAPI`)** – Built with `BWindow`, `BColumnListView`, `BLayoutBuilder`, and custom vector icons (`HVIF`).
* **Safe Dry-Run Preview & Diagnostic Log** – Inspect every file and folder before deletion via a generated report (`/tmp/BeClean_dryrun.log`) opened directly in `StyledEdit`.
* **Haiku-Specific System Cleaning** – Safely removes outdated `state_*` snapshots (preserving the 2 most recent states) and `transaction-*` folders, package repository caches, orphaned app settings in `/boot/home/config/settings/`, rotated logs, temp files, Trash, Bash history, Tracker queries, Recent items, `locatedb`, and crash/core dumps.
* **Automatic Browser Detection & Granular Cleaning** – Detects installed browsers (**Mozilla Firefox**, **LibreWolf**, **WebPositive**, **Falkon**, **QupZilla**, **Otter Browser**, **NetSurf**) and separates *Cache*, *Cookies*, *History*, *Saved passwords*, *Form history*, and *Session*.
* **Custom Presets & Instant Bilingual UI (EN / PL)** – Built-in **Default (Safe)** preset, user-defined presets, and instant runtime language switching between English and Polish.

## Building from Source on Haiku

```bash
make
```

To build and install a native `.hpkg` package:

```bash
./build_hpkg.sh
```

## License

MIT License — see [LICENSE](LICENSE).
