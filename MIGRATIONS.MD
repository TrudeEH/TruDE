# Migrations

Temporary upgrade code to retire once all existing installations have migrated.

## Retire `hyprlock` package and generated config

- **Location:** `configure_lock` in `install.sh`
- **What it migrates:** Purges the previously installed `hyprlock` package and removes the generated `~/.config/hypr/hyprlock.conf` symlink and `~/.config/TruDE/theme/hyprlock.conf` file after replacing Hyprlock with TruDE's native Wayland lock screen (`scripts/lock/lock.c`).
- **Remove once migrated:** Delete the `dpkg-query` / `apt-get remove --purge -y hyprlock` check and the `hyprlock.conf` cleanup lines in `configure_lock` in `install.sh`, keeping only the `/etc/pam.d/trude-lock` install line.
