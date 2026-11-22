# SmartTouch Backup and Recovery

Backups cover regular files under the application's AppDataLocation, excluding symbolic links. They are written as a folder containing AES-256-GCM encrypted files and an encrypted manifest. PBKDF2-SHA-256 derives the encryption key from a user passphrase (minimum 12 characters) with a per-backup random salt. Limits are 32 MiB per file, 256 MiB total, and 1,024 files.

Recovery authenticates and decrypts entries into a new folder chosen by the user. It does not overwrite active files, restore operating-system state, include the application settings directory, or install an OS image. The user can inspect recovered data before manually moving files into the application data area. Keep the passphrase: it cannot be recovered from the backup.
