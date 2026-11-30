# SPDX-License-Identifier: MIT
SUMMARY = "Deploy the multiconfig guest payloads for Apollo Xen EFI and recovery"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
COMPATIBLE_MACHINE = "^apollo-qvp$"
PACKAGE_ARCH = "${MACHINE_ARCH}"
inherit deploy

do_deploy[mcdepends] = "mc::apollo-domc:zephyr-apollo-domc:do_deploy \
    mc::apollo-domd:apollo-xen-domd-initramfs:do_image_complete \
    mc::apollo-domu:zephyr-apollo-domu:do_deploy"

do_deploy() {
    dest="${DEPLOYDIR}/xen-guests"
    domc="${APOLLO_XEN_MC_TMPDIR}/apollo-domc/deploy/images/${MACHINE}"
    domd="${APOLLO_XEN_MC_TMPDIR}/apollo-domd/deploy/images/${MACHINE}"
    domu="${APOLLO_XEN_MC_TMPDIR}/apollo-domu/deploy/images/${MACHINE}"
    install -d "$dest"
    install -m 0644 "$domc/zephyr-apollo-domc.bin" "$dest/domc.bin"
    install -m 0644 "$domd/Image" "$dest/domd.Image"
    install -m 0644 "$domd/apollo-xen-domd-initramfs-${MACHINE}.cpio.gz" "$dest/domd.cpio.gz"
    install -m 0644 "$domd/devicetree/apollo-xen-domd.dtb" "$dest/domd.dtb"
    install -m 0644 "$domu/zephyr-apollo-domu.bin" "$dest/domu.bin"
    install -m 0644 "$domu/devicetree/apollo-xen-domu.dtb" "$dest/domu.dtb"
}
addtask deploy before do_build
