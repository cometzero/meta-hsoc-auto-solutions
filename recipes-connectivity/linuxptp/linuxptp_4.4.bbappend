# SPDX-License-Identifier: MIT

PACKAGE_ARCH:apollo-qvp = "${MACHINE_ARCH}"

# The simulated RPMsg bridge cannot sustain eight Sync/Follow_Up pairs
# per second alongside Pdelay. Wait for software timestamps under load.
do_install:append:apollo-qvp() {
    sed -i -e 's/^logSyncInterval[[:space:]].*/logSyncInterval          0/' \
           -e '/^time_stamping[[:space:]]/a tx_timestamp_timeout     100' \
           ${D}${sysconfdir}/linuxptp/ptp4l.conf
}
