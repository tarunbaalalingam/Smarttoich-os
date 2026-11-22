#!/bin/bash
set -Eeuo pipefail

: "${GITHUB_WORKSPACE:?GITHUB_WORKSPACE must point to the checked-out SmartTouch source}"
: "${ROOTFS_DIR:?pi-gen did not set ROOTFS_DIR}"

install -d -m 0755 "${ROOTFS_DIR}/opt/smarttouch/source"
cp -a "${GITHUB_WORKSPACE}/CMakeLists.txt" "${GITHUB_WORKSPACE}/apps" "${ROOTFS_DIR}/opt/smarttouch/source/"
