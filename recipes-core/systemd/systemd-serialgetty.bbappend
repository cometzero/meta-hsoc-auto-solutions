# SPDX-License-Identifier: MIT

# QBox coldplug can outlast systemd's default device deadline under host load.
# Keep the console login job pending without extending unrelated device jobs.
do_install:append:apollo-qvp() {
    units=${D}${sysconfdir}/systemd/system
    if [ -L "$units/getty.target.wants/serial-getty@ttyAMA0.service" ]; then
        install -d "$units/dev-ttyAMA0.device.d"
        printf '[Unit]\nJobRunningTimeoutSec=10min\n' > "$units/dev-ttyAMA0.device.d/qbox.conf"
    fi
}
