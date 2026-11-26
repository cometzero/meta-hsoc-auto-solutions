# SPDX-License-Identifier: MIT
SUMMARY = "Signed guest images and device trees for Apollo's Zephyr control domain"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
inherit deploy python3native
COMPATIBLE_MACHINE = "^apollo-qvp$"
PACKAGE_ARCH = "${MACHINE_ARCH}"
DEPENDS = "apollo-xen-recovery-key-native python3-pycryptodomex-native cpio-native"
do_compile[depends] += "virtual/kernel:do_deploy apollo-xen-domd-initramfs:do_image_complete zephyr-apollo-domu:do_deploy apollo-xen-dt:do_deploy"
do_compile[cleandirs] = "${B}/archive"

do_compile() {
    cd ${B}/archive
    install -m 0644 ${DEPLOY_DIR_IMAGE}/Image domd.Image
    install -m 0644 ${DEPLOY_DIR_IMAGE}/apollo-xen-domd-initramfs-${MACHINE}.cpio.gz domd.cpio.gz
    install -m 0644 ${DEPLOY_DIR_IMAGE}/devicetree/apollo-xen-domd.dtb domd.dtb
    install -m 0644 ${DEPLOY_DIR_IMAGE}/zephyr-apollo-domu.bin domu.bin
    install -m 0644 ${DEPLOY_DIR_IMAGE}/devicetree/apollo-xen-domu.dtb domu.dtb
    ${PYTHON} ${STAGING_DATADIR_NATIVE}/apollo-xen-recovery/recovery.py sign "${HSOC_APOLLO_XEN_RECOVERY_KEY}" .
    touch -d "@${SOURCE_DATE_EPOCH}" *
    printf '%s\n' domd.Image domd.cpio.gz domd.dtb domu.bin domu.dtb manifest.sha256 manifest.sig |
        cpio -o --format=newc --owner=0:0 --reproducible --quiet > ${B}/apollo-xen-recovery.cpio
}

do_deploy() {
    install -Dm 0644 ${B}/apollo-xen-recovery.cpio ${DEPLOYDIR}/apollo-xen-recovery.cpio
}
addtask deploy after do_compile before do_build
