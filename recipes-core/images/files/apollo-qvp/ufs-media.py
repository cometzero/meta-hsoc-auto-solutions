#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build the remaining Apollo UFS logical units alongside a 4 KiB WIC."""

import argparse
import json
from pathlib import Path
import subprocess
import tempfile


SECTOR = 4096
MIB = 1024 * 1024
# Two banks for QEMU RPMB region zero, each with a 512-byte header and 512 KiB data.
RPMB_BYTES = 2 * (512 + 512 * 1024)


def partition_table(image):
    result = subprocess.check_output(
        ["sfdisk", "--sector-size", str(SECTOR), "--json", image])
    table = json.loads(result)["partitiontable"]
    for part in table["partitions"]:
        del part["node"]
    del table["device"]
    return table


def make_boot_lu(path, slot):
    # The boot WLUN serves a raw script. U-Boot's shared environment loads
    # boot.scr and the normal EFI boot path from the user LU's ESP.
    with tempfile.TemporaryDirectory() as tmp:
        cmd = Path(tmp) / "boot.cmd"
        cmd.write_text(f"echo Apollo UFS BootLU{slot}\nrun boot_ufs_esp\n", encoding="ascii")
        subprocess.run(["mkimage", "-A", "arm64", "-O", "linux", "-T", "script",
                        "-C", "none", "-d", cmd, path], check=True)
    if path.stat().st_size > 64 * 1024:
        raise ValueError("UFS boot script exceeds the U-Boot read window")
    with path.open("r+b") as stream:
        stream.truncate(4 * MIB)


def make_capsule_lu(path, deploy):
    # Keep the capsule disk's DOS layout and file names. Both the partition
    # start in the MBR and BPB_HiddSec in the FAT header count UFS sectors.
    start = MIB // SECTOR
    with path.open("wb") as stream:
        stream.truncate(33 * MIB)
    subprocess.run(["sfdisk", "--quiet", "--sector-size", str(SECTOR), path],
                   input=f"label: dos\nlabel-id: 0x55465303\nstart={start},type=ef\n",
                   text=True, check=True)
    subprocess.run(["mkfs.vfat", "--invariant", "-S", str(SECTOR), "-s", "1",
                    "-F", "16", "--offset", str(start), "-h", str(start),
                    "-n", "CAPSULE", path], check=True)
    for prefix, name in (("", "fw.cap"), ("partial-update-", "partial-fw.cap")):
        source = deploy / f"{prefix}efi-capsule-image.img.uefi.capsule"
        subprocess.run(["mcopy", "-m", "-i", f"{path}@@{MIB}", source,
                        f"::/{name}"], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output_prefix", type=Path)
    parser.add_argument("link_name")
    parser.add_argument("deploy", type=Path)
    parser.add_argument("--capsules", action="store_true")
    args = parser.parse_args()

    def output(suffix):
        return Path(f"{args.output_prefix}.{suffix}")

    def media(suffix):
        return {"file": f"{args.link_name}.{suffix}", "bytes": output(suffix).stat().st_size}

    table = partition_table(output("wic"))
    if (table["label"] != "gpt" or table["sectorsize"] != SECTOR or
            [p.get("name") for p in table["partitions"]] != ["ESP", "rootfs"]):
        raise ValueError("expected a 4 KiB UFS GPT with ESP and rootfs partitions")
    units = [dict(media("wic"), lun=0, partition_table=table)]
    for slot in (0, 1):
        suffix = f"ufs-boot{slot}.img"
        make_boot_lu(output(suffix), slot)
        units.append(dict(media(suffix), lun=slot + 1, boot_id=slot + 1))
    if args.capsules:
        suffix = "ufs-capsule.img"
        make_capsule_lu(output(suffix), args.deploy)
        units.append(dict(media(suffix), lun=3, partition_table=partition_table(output(suffix))))

    # This is a factory image. Runtime writes belong to a persistent private
    # copy, never to Yocto's deploy directory.
    with output("ufs-rpmb.img").open("wb") as stream:
        stream.truncate(RPMB_BYTES)
    manifest = {"logical_block_size": SECTOR, "logical_units": units,
                "rpmb": media("ufs-rpmb.img")}
    output("ufs.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
