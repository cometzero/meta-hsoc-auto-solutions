# SPDX-License-Identifier: MIT
SUMMARY = "Submit Mali v15 compute streams to the QBox TMEx model"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
COMPATIBLE_MACHINE = "^apollo-qvp$"
SRC_URI = "file://tmex-compute.c file://tmex_kernels.h"
S = "${UNPACKDIR}"
RDEPENDS:${PN} = "panthor-control"

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} tmex-compute.c -o tmex-compute
}

do_install() {
    install -Dm0755 tmex-compute ${D}${bindir}/tmex-compute
}
