#!/usr/bin/env bash
# Build a safe bring-up image by customizing a validated Raspberry Pi OS image.
# This does not claim the classroom applications are complete or hardware-tested.
set -Eeuo pipefail

VERSION="1.0.0"
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
IMAGE_DIR="${SCRIPT_DIR}/image"
OUTPUT_IMAGE="${IMAGE_DIR}/SmartTouch-OS-v${VERSION}.img"
APP_SOURCE="${SCRIPT_DIR}/smarttouch-app"
VALIDATOR="${SCRIPT_DIR}/tools/validate-image.py"
if [[ ! -f "${VALIDATOR}" ]]; then
    VALIDATOR="${SCRIPT_DIR}/../tools/validate-image.py"
fi
WORK_DIR="$(mktemp -d "${TMPDIR:-/tmp}/smarttouch-build.XXXXXX")"
MOUNT_BOOT="${WORK_DIR}/boot"
MOUNT_ROOT="${WORK_DIR}/root"
LOOP_DEVICE=""
CANDIDATE=""

log_info() { printf '[INFO] %s\n' "$*"; }
log_error() { printf '[ERROR] %s\n' "$*" >&2; }

cleanup() {
    set +e
    mountpoint -q "${MOUNT_ROOT}" && umount "${MOUNT_ROOT}"
    mountpoint -q "${MOUNT_BOOT}" && umount "${MOUNT_BOOT}"
    [[ -n "${LOOP_DEVICE}" ]] && losetup -d "${LOOP_DEVICE}"
    [[ -n "${CANDIDATE}" && -f "${CANDIDATE}" ]] && rm -f -- "${CANDIDATE}"
    rm -rf -- "${WORK_DIR}"
}
trap cleanup EXIT

if [[ "${EUID}" -ne 0 ]]; then
    log_error "Run this builder with sudo so it can mount image partitions."
    exit 1
fi

if [[ "$#" -ne 1 || ! -f "$1" ]]; then
    log_error "Usage: sudo $0 /path/to/validated-raspios-arm64.img"
    exit 2
fi
BASE_IMAGE="$(realpath -- "$1")"
for tool in python3 losetup mount umount mountpoint; do
    command -v "${tool}" >/dev/null || { log_error "Missing required tool: ${tool}"; exit 1; }
done
[[ -f "${VALIDATOR}" ]] || { log_error "Image validator is missing: ${VALIDATOR}"; exit 1; }
[[ -d "${APP_SOURCE}" ]] || { log_error "SmartTouch app source is missing: ${APP_SOURCE}"; exit 1; }

log_info "Checking Raspberry Pi 4 boot files and root device in base image."
python3 "${VALIDATOR}" "${BASE_IMAGE}"

mkdir -p "${IMAGE_DIR}" "${MOUNT_BOOT}" "${MOUNT_ROOT}"
CANDIDATE="$(mktemp "${IMAGE_DIR}/.SmartTouch-OS-v${VERSION}.candidate.XXXXXX")"
log_info "Copying validated base image to a candidate file."
cp --reflink=auto --sparse=always -- "${BASE_IMAGE}" "${CANDIDATE}"

LOOP_DEVICE="$(losetup --find --show --partscan "${CANDIDATE}")"
if command -v udevadm >/dev/null; then
    udevadm settle || true
fi
for _ in $(seq 1 20); do
    [[ -b "${LOOP_DEVICE}p1" && -b "${LOOP_DEVICE}p2" ]] && break
    sleep 0.25
done
if [[ ! -b "${LOOP_DEVICE}p1" || ! -b "${LOOP_DEVICE}p2" ]]; then
    log_error "Partition devices were not exposed. Use a Linux host with loop partition scanning enabled."
    exit 1
fi

mount "${LOOP_DEVICE}p1" "${MOUNT_BOOT}"
mount "${LOOP_DEVICE}p2" "${MOUNT_ROOT}"

# Preserve Raspberry Pi firmware configuration and add only safe display defaults.
if ! grep -q '^# SmartTouch display defaults$' "${MOUNT_BOOT}/config.txt"; then
    cat >> "${MOUNT_BOOT}/config.txt" <<'CONFIG'

# SmartTouch display defaults
hdmi_force_hotplug=1
hdmi_group=2
hdmi_mode=82
hdmi_drive=2
config_hdmi_boost=4
arm_64bit=1
gpu_mem=64
CONFIG
fi

install -d -m 0755 "${MOUNT_ROOT}/opt/smarttouch"
cp -a -- "${APP_SOURCE}/." "${MOUNT_ROOT}/opt/smarttouch/"
printf 'smarttouch\n' > "${MOUNT_ROOT}/etc/hostname"

# Do not overwrite the source image or replace an existing output until checks pass.
sync
umount "${MOUNT_ROOT}"
umount "${MOUNT_BOOT}"
losetup -d "${LOOP_DEVICE}"
LOOP_DEVICE=""

log_info "Validating the candidate image before publishing it."
python3 "${VALIDATOR}" "${CANDIDATE}"
mv -f -- "${CANDIDATE}" "${OUTPUT_IMAGE}"
CANDIDATE=""
log_info "Bring-up image created: ${OUTPUT_IMAGE}"
log_info "This stage preserves the Raspberry Pi OS boot/root files and stages the app; kiosk startup and the remaining modules are still under development."


