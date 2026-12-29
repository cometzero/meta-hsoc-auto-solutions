# SPDX-License-Identifier: MIT

# Included by the two baremetal images only. Wic makes the GPT and both
# filesystems with the logical sector size advertised by the UFS device.
APOLLO_QVP_UFS:apollo-qvp = "${USING_WIC}"
WIC_CREATE_EXTRA_ARGS:append:apollo-qvp = " --sector-size 4096"
BOOTLOADER_LINUX_APPEND:append:apollo-qvp = " rootwait"

APOLLO_UFS_TOOL := "${THISDIR}/../files/apollo-qvp/ufs-media.py"
APOLLO_UFS_CAPSULES = "${@bb.utils.contains('BUILD_UEFI_CAPSULE', '1', '--capsules', '', d)}"

python () {
    if d.getVar('APOLLO_QVP_UFS') != '1':
        return

    # Register the additional media with image.bbclass for the same symlinks
    # and image output manifest as the corresponding versioned WIC.
    subimages = ' ufs-boot0.img ufs-boot1.img ufs-rpmb.img ufs.json'
    depends = ' u-boot-tools-native:do_populate_sysroot util-linux-native:do_populate_sysroot'
    if d.getVar('APOLLO_UFS_CAPSULES'):
        subimages += ' ufs-capsule.img'
        depends += ' efi-capsule-update-disk-image-apollo-qvp:do_deploy'
    d.appendVarFlag('do_image_wic', 'subimages', subimages)
    d.appendVarFlag('do_image_wic', 'depends', depends)
    d.appendVarFlag('do_image_wic', 'file-checksums', ' ' + d.getVar('APOLLO_UFS_TOOL') + ':True')
}

IMAGE_CMD:wic:append:apollo-qvp () {
    PSEUDO_UNLOAD=1 nativepython3 "${APOLLO_UFS_TOOL}" \
        "${IMGDEPLOYDIR}/${IMAGE_NAME}" "${IMAGE_LINK_NAME}" \
        "${DEPLOY_DIR_IMAGE}" ${APOLLO_UFS_CAPSULES}
}
