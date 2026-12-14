# SPDX-License-Identifier: MIT

PACKAGE_ARCH:apollo-qvp = "${MACHINE_ARCH}"

# Match the CL1 QVP overlay. Leave RPMsg bandwidth for CAM and allow
# the software TX timestamp to arrive under load.
do_install:append:apollo-qvp() {
    sed -i -e 's/^logSyncInterval[[:space:]].*/logSyncInterval          1/' \
           -e '/^logSyncInterval[[:space:]]/a logAnnounceInterval      1' \
           -e '/^time_stamping[[:space:]]/a tx_timestamp_timeout     3000' \
           ${D}${sysconfdir}/linuxptp/ptp4l.conf
}
