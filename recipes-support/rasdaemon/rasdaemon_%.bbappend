# SPDX-License-Identifier: MIT

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
PACKAGE_ARCH:apollo-qvp = "${MACHINE_ARCH}"
SRC_URI:append:apollo-qvp = " file://0001-ras-record-wait-for-short-lived-SQLite-readers.patch"
