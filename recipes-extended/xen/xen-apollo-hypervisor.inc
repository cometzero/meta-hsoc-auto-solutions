# SPDX-License-Identifier: MIT
require xen-apollo-externalsrc.inc

SRCTREECOVEREDTASKS += "do_post_patch"
KCONFIG_CONFIG_ROOTDIR = "${B}/xen"
CONFIGURE_FILES = "Kconfig Kconfig.* ${S}/xen/arch/arm/configs/arm64_defconfig ${S}/xen/tools/kconfig/merge_config.sh"

# Pass the OE cross tools on make's command line without rewriting StdGNU.mk.
EXTRA_OEMAKE += "CC='${CC}' CPP='${CPP}' LD='${LD}'"

do_configure() {
    unset CFLAGS
    install -d "${B}/xen"
    oe_runmake -C "${S}/xen" O="${B}/xen" defconfig
    "${S}/xen/tools/kconfig/merge_config.sh" -m -O "${B}/xen" \
        "${B}/xen/.config" ${@' '.join(find_cfgs(d))}
    oe_runmake -C "${S}/xen" O="${B}/xen" olddefconfig
}

do_compile() {
    oe_runmake -C "${S}/xen" O="${B}/xen" build PYTHON="${PYTHON}" \
        EXTRA_CFLAGS_XEN_CORE="${EXTRA_CFLAGS_XEN_CORE}"
}

do_install() {
    oe_runmake -C "${S}/xen" O="${B}/xen" DESTDIR="${D}" install
}

do_savedefconfig() {
    oe_runmake -C "${B}/xen" savedefconfig
    bbplain "Saved defconfig to ${B}/xen/defconfig"
}
