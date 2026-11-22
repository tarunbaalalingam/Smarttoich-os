# SmartTouch Classroom Bridge

Stage 5 provides a provider-neutral, self-hostable HTTPS relay, a phone browser app, a bounded Pi-side Python client, and Qt desktop synchronization. The relay stores one versioned JSON snapshot per classroom device in SQLite. It supports lesson notes and the latest whiteboard handoff. Concurrent edits use revision numbers and return HTTP 409 instead of silently overwriting newer data.

The Classroom Bridge module is now available in the Qt shell. Sync is explicit: the Pi fetches the current cloud revision, merges phone-created notes by ID, restores a newer handoff when its lesson exists locally, then publishes the merged snapshot. It is safe to leave unconfigured; all local features continue to work offline.

## Cloud deployment

The relay is a separate cloud service and is not installed or run on the Raspberry Pi. Use a cloud host or VM with Docker Compose and persistent storage. Put a trusted TLS proxy in front of the app. The Compose service binds to loopback port 8088; never expose that port directly. The sample Caddy configuration obtains HTTPS for a configured domain. FastAPI's deployment documentation describes TLS termination at a trusted proxy and the forwarded headers used behind it: [HTTPS deployment](https://fastapi.tiangolo.com/deployment/https/) and [proxy configuration](https://fastapi.tiangolo.com/advanced/behind-a-proxy/).

Set independent random ADMIN_TOKEN and TOKEN_PEPPER values of at least 32 characters through the deployment environment. Create a device with POST /admin/v1/devices using the admin bearer token. The response includes a device token once; securely configure it on the Pi and enter the same token in the phone page. Revoke a lost phone or device with DELETE /admin/v1/devices/{deviceId}. The phone stores the token in that browser profile's local storage; revocation invalidates it.

The Qt application reads SMARTTOUCH_BRIDGE_URL and SMARTTOUCH_BRIDGE_TOKEN from its protected service environment. The URL must use HTTPS. Use a root-readable environment file for the service, with owner and mode restricted on the Pi. The Settings Centre will provide an in-product configuration workflow in a later stage. This repository does not create a cloud account, publish a service, or contain credentials.

## Data and security limits

- Admin and device credentials are random bearer secrets. Device tokens are stored as keyed HMAC digests; the pepper and admin token are required environment secrets.
- Requests and stored snapshots are capped at 8 MiB. Lessons, notes, and board strokes have count and length bounds.
- The server uses SQLite on a persistent volume, a non-root container user, and restrictive database file permissions.
- The phone UI calls only same-origin APIs, creates content with text nodes, and does not enable cross-origin access.
- The Pi refuses non-HTTPS endpoints and redirects. Local work remains available if the relay is unreachable.
- A 409 revision conflict requires a fresh manual sync; the app never retries a stale overwrite automatically.
- Back up the relay database volume before upgrades. Rotating TOKEN_PEPPER invalidates issued device tokens, so revoke and re-enroll devices after rotation.
- The relay database contains lesson notes and handoffs. Protect it as classroom data and apply retention rules appropriate to your deployment.

## API

- GET /v1/snapshot returns the current revision and snapshot.
- PUT /v1/snapshot requires expectedRevision and a validated snapshot; it returns 409 when the revision has changed.
- POST /admin/v1/devices creates a device and returns its token once.
- DELETE /admin/v1/devices/{deviceId} revokes that device token.
- GET /healthz is a non-sensitive liveness check.

The relay is provider-neutral and implements no account signup, billing, public directory, or unauthenticated pairing.
