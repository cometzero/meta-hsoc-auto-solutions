# SPDX-License-Identifier: MIT
SUMMARY = "Apollo Linux driver-domain initialization and VirtIO backend"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"
COMPATIBLE_MACHINE = "^apollo-qvp$"

SRC_URI = "file://init file://status file://backend.c file://uart3.c file://power.c"
S = "${UNPACKDIR}"
DEPENDS = "xen-tools yajl"
RDEPENDS:${PN} = "busybox qemu-system-aarch64"

inherit pkgconfig update-alternatives

ALTERNATIVE:${PN} = "poweroff reboot"
ALTERNATIVE_LINK_NAME[poweroff] = "${base_sbindir}/poweroff"
ALTERNATIVE_LINK_NAME[reboot] = "${base_sbindir}/reboot"
ALTERNATIVE_TARGET[poweroff] = "${sbindir}/apollo-xen-power"
ALTERNATIVE_TARGET[reboot] = "${sbindir}/apollo-xen-power"
ALTERNATIVE_PRIORITY = "100"

do_compile() {
    ${CC} ${CFLAGS} ${CPPFLAGS} ${S}/power.c -o ${B}/apollo-xen-power ${LDFLAGS}
    ${CC} ${CFLAGS} ${CPPFLAGS} ${S}/uart3.c -o ${B}/apollo-xen-uart3 ${LDFLAGS}
    ${CC} ${CFLAGS} ${CPPFLAGS} ${S}/backend.c -o ${B}/apollo-xen-backend \
        ${LDFLAGS} $(pkg-config --cflags --libs xenstore yajl)
}

do_install() {
    install -D -m 0755 ${S}/status ${D}${bindir}/status
    install -Dm0755 ${B}/apollo-xen-power ${D}${sbindir}/apollo-xen-power
    install -Dm0755 ${S}/init ${D}/init
    install -Dm0755 ${B}/apollo-xen-uart3 ${D}${sbindir}/apollo-xen-uart3
    install -Dm0755 ${B}/apollo-xen-backend ${D}${sbindir}/apollo-xen-backend
}

FILES:${PN} += "/init"

python install_reference_sector() {
    from pathlib import Path
    directory = Path(d.getVar("D")) / d.getVar("datadir").lstrip("/") / d.getVar("PN")
    directory.mkdir(parents=True, exist_ok=True)
    (directory / "readonly.img").write_bytes(bytes((n + 0x31) & 0xff for n in range(512)))
}
do_install[postfuncs] += "install_reference_sector"
