# SPDX-License-Identifier: MIT
SUMMARY = "Public verification key for the Apollo Xen recovery bundle"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
SRC_URI = "file://recovery.py"
inherit python3native native
DEPENDS += "python3-pycryptodomex-native"

do_compile[file-checksums] += "${HSOC_APOLLO_XEN_RECOVERY_KEY}:${@os.path.isfile(d.getVar('HSOC_APOLLO_XEN_RECOVERY_KEY'))}"
do_compile() {
    test -r "${HSOC_APOLLO_XEN_RECOVERY_KEY}" || bbfatal "Provision HSOC_APOLLO_XEN_RECOVERY_KEY or run ./yocto_build.sh --xen"
    ${PYTHON} ${UNPACKDIR}/recovery.py public "${HSOC_APOLLO_XEN_RECOVERY_KEY}" ${B}/public-key.bin
}

do_install() {
    install -d ${D}${datadir}/apollo-xen-recovery
    install -m 0644 ${B}/public-key.bin ${UNPACKDIR}/recovery.py ${D}${datadir}/apollo-xen-recovery/
}
