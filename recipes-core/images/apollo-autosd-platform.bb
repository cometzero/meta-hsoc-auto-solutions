SUMMARY = "Apollo AutoSD firmware-only QBox launch configuration"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
COMPATIBLE_MACHINE = "apollo-qvp"
inherit deploy qboxboot
QBOX_PROVIDER = "qbox-apollo-qvp-native"
QBOX_EXE = "platforms-vp"
QBOX_CONFIG = "platforms/apollo/apollo-qvp-saturn-v.lua"
QBOX_APOLLO_NUM_CPUS = "${PC_CPUS_COUNT}"
QBOX_ENV_PASSTHROUGH = "QBOX_APOLLO_NUM_CPUS"
QBOX_IMAGES[ap_flash] = "ap-flash-image.img"
QBOX_IMAGES[ap_bl2_elf] = "bl2-apollo_qvp.elf"
QBOX_IMAGES[provisioning_bundle] = "combined_provisioning_message.bin"
QBOX_IMAGES[rse_flash] = "rse-flash-image.img"
QBOX_IMAGES[rse_otp] = "rse-otp-image.img"
QBOX_IMAGES[rse_rom] = "rse-rom-image.img"
QBOX_IMAGES[si0_ramfw] = "si0_ramfw.bin"
QBOX_IMAGES[si_cl1] = "zephyr-demos-cl1.bin"
IMGDEPLOYDIR = "${DEPLOYDIR}"
IMAGE_NAME = "apollo-autosd-platform-${MACHINE}"
IMAGE_LINK_NAME = "${IMAGE_NAME}"
deltask do_write_qboxboot_conf
python do_deploy() {
    import hashlib
    import json
    import os

    bb.build.exec_func("do_write_qboxboot_conf", d)
    directory = d.getVar("DEPLOY_DIR_IMAGE")
    filenames = [d.expand(value) for key, value in d.getVarFlags("QBOX_IMAGES").items() if not key.startswith("_")]
    filenames.append("efi-capsule-update-disk-image-apollo-qvp.img")
    artifacts = {}
    for filename in filenames:
        with open(os.path.join(directory, filename), "rb") as stream:
            artifacts[filename] = hashlib.file_digest(stream, "sha256").hexdigest()
    platform = {
        "schema_version": 1,
        "machine": d.getVar("MACHINE"),
        "variant": d.getVar("RD_ASPEN_VARIANT"),
        "ap_cpus": int(d.getVar("PC_CPUS_COUNT")),
        "pfdi": d.getVar("PFDI_SUPPORT") == "1",
        "artifacts": artifacts,
    }
    with open(os.path.join(d.getVar("DEPLOYDIR"), "apollo-autosd-platform.json"), "w") as stream:
        json.dump(platform, stream, indent=2, sort_keys=True)
        stream.write("\n")
}
do_deploy[depends] += "${@qboxboot_provider_dep(d)} firmware-apollo-qvp:do_deploy scp-firmware:do_deploy zephyr-demos-cl1:do_deploy efi-capsule-update-disk-image-apollo-qvp:do_deploy"
do_deploy[vardeps] += "MACHINE RD_ASPEN_VARIANT PC_CPUS_COUNT PFDI_SUPPORT QBOX_IMAGES"
addtask deploy after do_compile before do_build
