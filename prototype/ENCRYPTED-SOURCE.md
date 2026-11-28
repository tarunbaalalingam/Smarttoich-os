# Encrypted Python kiosk source bundle

`SmartTouch-OS-source-2026-11-28.tar.gz.gpg` is a GPG symmetric-encryption archive of the SmartTouch OS source tree and documentation. It uses AES-256; the passphrase is intentionally not stored in this repository.

The bundle excludes generated disk images (`.img`, `.img.xz`, `.img.zst`, `.raw`, `.vdi`), image checksums, demo videos, caches, logs, and local credential overrides. The repository itself remains public, and this encrypted archive does not make existing repository files or history private.

Install GnuPG, then decrypt the archive interactively (GPG will prompt for the passphrase):

```sh
gpg --output SmartTouch-OS-source.tar.gz --decrypt prototype/SmartTouch-OS-source-2026-11-28.tar.gz.gpg
tar -xzf SmartTouch-OS-source.tar.gz
```