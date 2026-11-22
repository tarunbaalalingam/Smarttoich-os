# Deploy the provider-neutral Classroom Bridge relay

This guide runs the relay on a Linux VM you control. The Pi image does not host the relay. You need an always-on VM, a DNS name you control, SSH access, and permission to open inbound TCP ports 80 and 443. The relay remains optional; the Pi continues to work offline.

## 1. Prepare the VM and domain

Choose a supported 64-bit Linux VM and point a DNS A record (and, if used, AAAA record) for a name such as `bridge.example.edu` at it. Allow inbound TCP 80 and 443 in both the VM provider firewall and the VM firewall. Restrict SSH to administrator addresses where possible. Caddy uses those public ports to obtain and renew HTTPS certificates automatically. See [Caddy automatic HTTPS](https://caddyserver.com/docs/automatic-https).

Install Python 3 if it is not already present; the enrollment helper uses only Python's standard library. Install Docker Engine and its Compose plugin from Docker's official package repository by following [Docker Engine installation](https://docs.docker.com/engine/install/) and [Compose plugin installation](https://docs.docker.com/compose/install/linux/). Keep using `sudo docker ...`; do not add a general login account to the `docker` group, which grants root-equivalent access.

Install Caddy using its [official installation instructions](https://caddyserver.com/docs/install). The example Caddyfile in this directory sends public HTTPS traffic to the relay's loopback-only port. Do not open port 8088 publicly.

## 2. Copy and start the relay

From a trusted computer with a checkout of the private repository, copy only the relay service directory to the VM. Replace `vm.example.edu` with the VM's SSH host:

```sh
scp -r services/cloud-relay vmuser@vm.example.edu:/tmp/smarttouch-cloud-relay
ssh vmuser@vm.example.edu
sudo install -d -o root -g root -m 0750 /opt/smarttouch-cloud
sudo cp -a /tmp/smarttouch-cloud-relay/. /opt/smarttouch-cloud/
sudo chown -R root:root /opt/smarttouch-cloud
```

Generate two independent secrets on the VM. This writes them directly to a root-only `.env` file; never copy that file into Git or a public support request:

```sh
sudo bash -c 'cd /opt/smarttouch-cloud && umask 077 && printf "ADMIN_TOKEN=%s\\nTOKEN_PEPPER=%s\\n" "$(openssl rand -hex 32)" "$(openssl rand -hex 32)" > .env && chmod 600 .env'
```

Start the service. Compose reads `.env` from the current directory. The relay binds to `127.0.0.1:8088` and stores its SQLite database in a named Docker volume:

```sh
cd /opt/smarttouch-cloud
sudo docker compose up -d --build
sudo docker compose ps
```

Install the included Caddy configuration and replace the sample hostname with your DNS name:

```sh
sudo cp /opt/smarttouch-cloud/Caddyfile.example /etc/caddy/Caddyfile
sudo sed -i 's/relay.example.com/bridge.example.edu/' /etc/caddy/Caddyfile
sudo caddy validate --config /etc/caddy/Caddyfile
sudo systemctl enable --now caddy
sudo systemctl reload caddy
```

Check that the public health endpoint responds over TLS:

```sh
curl --fail --silent --show-error https://bridge.example.edu/healthz
```

Open `https://bridge.example.edu` on a phone. The page is the phone browser app; it is served from the same origin as the relay API.

## 3. Create a device token and pair the phone

Use the enrollment helper to create a device. It reads the admin secret from the root-only `.env` file, prompts without echoing if the variable is absent, and saves the one-time device token to a new mode-0600 JSON file without printing the token:

```sh
cd /opt/smarttouch-cloud
sudo bash -c 'cd /opt/smarttouch-cloud && set -a && . ./.env && set +a && exec python3 scripts/device-admin.py https://bridge.example.edu create --name classroom-display'
```

Read the printed token file locally when you are ready to enter it, then remove that file after both clients are paired:

```sh
DEVICE_ID=replace-with-device-uuid
sudo cat "/opt/smarttouch-cloud/smarttouch-device-${DEVICE_ID}.json"
sudo rm -- "/opt/smarttouch-cloud/smarttouch-device-${DEVICE_ID}.json"
```

On the Pi, open Classroom Bridge, enter `https://bridge.example.edu` and the device token, save, then choose **Sync now**. On the phone, open that same HTTPS URL and enter the same device token. The admin token and pepper stay on the VM; never enter them on the Pi or phone.

To revoke a lost or replaced device, use its device ID:

```sh
DEVICE_ID=replace-with-device-uuid
sudo bash -c 'cd /opt/smarttouch-cloud && set -a && . ./.env && set +a && exec python3 scripts/device-admin.py https://bridge.example.edu revoke "$1"' _ "$DEVICE_ID"
```

Revocation invalidates the device token. Create a new device token and enter it on the Pi and phone.

## 4. Back up and recover relay data

Back up before upgrading the service. The SQLite online backup API produces a consistent copy while the relay is running. Store backups outside the container volume, restrict their permissions, and encrypt any copy moved off the VM; the database contains classroom data:

```sh
sudo install -d -o root -g root -m 0700 /var/backups/smarttouch
cd /opt/smarttouch-cloud
CID=$(sudo docker compose ps -q classroom-bridge)
sudo docker exec "$CID" python -c 'import sqlite3; source=sqlite3.connect("/data/classroom-bridge.sqlite3"); target=sqlite3.connect("/tmp/relay-backup.sqlite3"); source.backup(target); target.close(); source.close()'
BACKUP=/var/backups/smarttouch/relay-$(date -u +%Y%m%dT%H%M%SZ).sqlite3
sudo docker cp "$CID:/tmp/relay-backup.sqlite3" "$BACKUP"
sudo docker exec "$CID" rm -f /tmp/relay-backup.sqlite3
sudo chmod 0600 "$BACKUP"
```

Keep a protected copy of the matching application revision and an encrypted off-VM backup of `.env`. The pepper is needed to verify existing device tokens; changing it invalidates every enrolled token.

To restore a database backup, stop the relay first. Make a temporary root-owned restore directory that the container's UID 10001 can read, copy the chosen backup there, then run SQLite's backup API from a one-off container attached to the same volume:

```sh
sudo install -d -o root -g 10001 -m 0750 /var/backups/smarttouch/restore
BACKUP_FILE=/var/backups/smarttouch/relay-20261122T120000Z.sqlite3
sudo install -o root -g 10001 -m 0640 "$BACKUP_FILE" /var/backups/smarttouch/restore/restore.sqlite3
cd /opt/smarttouch-cloud
sudo docker compose stop classroom-bridge
sudo docker compose run --rm --no-deps -v /var/backups/smarttouch/restore:/backup:ro --entrypoint python classroom-bridge -c 'import os, sqlite3; from pathlib import Path; source=sqlite3.connect("/backup/restore.sqlite3"); assert source.execute("PRAGMA integrity_check").fetchone()[0] == "ok", "backup integrity check failed"; destination="/data/classroom-bridge.sqlite3"; temporary=destination+".restore-tmp"; target=sqlite3.connect(temporary); source.backup(target); target.close(); source.close(); os.chmod(temporary, 0o600); [Path(destination+suffix).unlink(missing_ok=True) for suffix in ("-wal", "-shm")]; os.replace(temporary, destination)'
sudo docker compose up -d classroom-bridge
sudo rm -f /var/backups/smarttouch/restore/restore.sqlite3
sudo rmdir /var/backups/smarttouch/restore
```

Check `https://bridge.example.edu/healthz` and run an explicit sync from both clients. Restore the application code revision that created the backup if a newer release changes the database schema.

## Updates and limits

Back up the database and `.env` before changing code or packages. Copy the reviewed relay source into `/opt/smarttouch-cloud`, then run `sudo docker compose up -d --build`. Keep port 8088 bound to loopback. Monitor disk space for the Docker volume and retain backups according to classroom data policy.

This deploys a small, self-hosted relay; it does not create a cloud account, domain, DNS record, or VM for you. A live phone connection begins only after you deploy the relay and enroll a token. Local lesson work remains available without the relay.
