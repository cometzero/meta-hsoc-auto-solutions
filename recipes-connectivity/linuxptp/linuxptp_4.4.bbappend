# SPDX-License-Identifier: MIT

PACKAGE_ARCH:apollo-qvp = "${MACHINE_ARCH}"

# Match the CL1 QVP overlay. Leave RPMsg bandwidth for CAM and allow
# the software TX timestamp to arrive under load.
do_install:append:apollo-qvp() {
    sed -i -e 's/^logSyncInterval[[:space:]].*/logSyncInterval          1/' \
           -e '/^logSyncInterval[[:space:]]/a logAnnounceInterval      1' \
           -e '/^time_stamping[[:space:]]/a tx_timestamp_timeout     3000' \
           ${D}${sysconfdir}/linuxptp/ptp4l.conf

    # RPMsg can announce ethsi1 after multi-user.target's device job expires.
    # Start on netdev appearance, retaining the template's After= and BindsTo=.
    units=${D}${sysconfdir}/systemd/system
    if [ -L "$units/multi-user.target.wants/ptp4l@ethsi1.service" ]; then
        install -d "$units/sys-subsystem-net-devices-ethsi1.device.wants"
        mv "$units/multi-user.target.wants/ptp4l@ethsi1.service" \
            "$units/sys-subsystem-net-devices-ethsi1.device.wants/"
    fi
}
