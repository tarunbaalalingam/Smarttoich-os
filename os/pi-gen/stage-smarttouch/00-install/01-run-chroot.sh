#!/bin/bash
set -Eeuo pipefail

cmake -S /opt/smarttouch/source -B /tmp/smarttouch-build -GNinja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr
cmake --build /tmp/smarttouch-build --parallel 2
cmake --install /tmp/smarttouch-build
rm -rf /tmp/smarttouch-build /opt/smarttouch/source

getent group seat >/dev/null || groupadd --system seat
usermod -aG video,render,input,seat smarttouch
gpasswd -d smarttouch sudo >/dev/null 2>&1 || true
passwd --lock smarttouch

install -d -m 0755 /etc/systemd/system/getty@tty1.service.d
cat > /etc/systemd/system/getty@tty1.service.d/10-smarttouch-autologin.conf <<'UNIT'
[Service]
ExecStart=
ExecStart=-/sbin/agetty --autologin smarttouch --noclear %I $TERM
UNIT

install -d -m 0755 /home/smarttouch/.config/labwc
cat > /home/smarttouch/.bash_profile <<'PROFILE'
if [ "$(tty 2>/dev/null)" = "/dev/tty1" ] && [ -z "${WAYLAND_DISPLAY:-}" ]; then
    export XDG_SESSION_TYPE=wayland
    export QT_QPA_PLATFORM=wayland
    exec dbus-run-session labwc
fi
PROFILE

cat > /home/smarttouch/.config/labwc/autostart <<'AUTOSTART'
/usr/bin/smarttouch-desktop
AUTOSTART

chmod 0644 /home/smarttouch/.bash_profile
chmod 0755 /home/smarttouch/.config/labwc/autostart
chown -R smarttouch:smarttouch /home/smarttouch/.config /home/smarttouch/.bash_profile

systemctl enable getty@tty1.service
systemctl enable seatd.service
systemctl disable ssh.service 2>/dev/null || true

apt-get purge -y build-essential cmake ninja-build libssl-dev qt6-base-dev \
    qt6-declarative-dev qt6-multimedia-dev qt6-pdf-dev
apt-get autoremove -y
apt-get clean
