# SPDX-License-Identifier: MIT

PACKAGE_ARCH:apollo-qvp = "${MACHINE_ARCH}"

do_install:append:apollo-qvp() {
    # The upstream oneshot skips the SI port permanently if RPMsg is late.
    units=${D}${sysconfdir}/systemd/system
    device=sys-subsystem-net-devices-ethsi1.device
    bridge=ovs-arm-auto-solutions-ovsbr0.service
    install -d "$units/$bridge.d" "$units/$device.d"
    printf '[Unit]\nWants=%s\nAfter=%s\n' "$device" "$device" > "$units/$bridge.d/hipc.conf"
    printf '[Unit]\nJobRunningTimeoutSec=10min\n' > "$units/$device.d/qbox.conf"
}
