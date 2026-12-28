# SPDX-License-Identifier: MIT
SUMMARY = "Run the Arm OpenCL demos on a QVP host GPU"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
COMPATIBLE_MACHINE = "^apollo-qvp$"
SRC_URI = "file://qvp-opencl"
S = "${UNPACKDIR}"
RDEPENDS:${PN} = "python3-core python3-netclient"

do_install() {
    install -Dm0755 ${UNPACKDIR}/qvp-opencl ${D}${bindir}/qvp-opencl
}
