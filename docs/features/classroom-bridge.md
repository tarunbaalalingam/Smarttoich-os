# SmartTouch Classroom Bridge

## Stage 5 cloud relay

This increment adds a provider-neutral, self-hostable HTTPS relay, a bounded Pi-side Python client, and a phone browser client. The relay stores one versioned JSON snapshot per classroom device in SQLite. It supports lesson notes and a saved whiteboard handoff; concurrent edits use a revision number and return HTTP 409 rather than silently overwriting newer data.

The relay is a separate cloud service. It is not installed or run on the Raspberry Pi. The Pi client requires Python 3 and receives its HTTPS URL and device token from protected runtime configuration. This branch does not put credentials in source control. The Qt shell is not yet wired to the client; the service and clients are groundwork for that integration, so the desktop module remains marked unavailable.

## Security and limits

- HTTPS must terminate at a trusted TLS reverse proxy. The app container binds to loopback only.
- Admin and device credentials are random bearer secrets. Device tokens are stored as keyed HMAC digests; the pepper and admin token are required environment secrets.
- Device token creation returns the token once. Revoke a device to invalidate its token.
- Snapshot request/response bodies are capped at 8 MiB. Lessons, notes, and board strokes have individual count and length bounds.
- SQLite state is stored on a persistent volume with a non-root container user and restrictive file mode.
- The phone UI uses same-origin API calls, constructs user content with text nodes, and stores its device token only in browser local storage. Use this only on a trusted phone profile; revoke the token if the phone is lost.
- Back up the relay database volume before upgrades. Rotating TOKEN_PEPPER invalidates every issued device token, so revoke and re-enroll devices after rotation. No cloud endpoint is included and no service is deployed by this repository change.

## Deploy

Use a cloud host or VM that supports Docker Compose and a persistent volume. Put a trusted TLS proxy in front of the loopback-only port 8088; do not expose port 8088 directly. Set two independent random secrets in the deployment environment, then start the Compose service. Keep the proxy as the only reachable route to the container and add request-rate limits there.

Create a device token with an authenticated POST to /admin/v1/devices using the admin bearer token and a JSON name. Save the returned device token securely; it cannot be retrieved. Enter that same token in the phone page. Configure the Pi client with the HTTPS base URL and the device token through a root-readable service environment file. The final Qt Settings Centre integration will provide the supported setup flow.

## API

- GET /v1/snapshot: returns the current revision and snapshot.
- PUT /v1/snapshot: requires expectedRevision and a validated snapshot. Returns 409 on a concurrent update.
- POST /admin/v1/devices: creates a device and returns its token once.
- DELETE /admin/v1/devices/{deviceId}: revokes that device token.
- GET /healthz: non-sensitive liveness check.

The relay is provider-neutral and implements no account signup, billing, public directory, or unauthenticated pairing.
