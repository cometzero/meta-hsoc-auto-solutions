# SPDX-License-Identifier: MIT
"""Encode the DomC trust anchor and sign a versioned guest recovery manifest."""
import hashlib
import sys
from pathlib import Path

from Cryptodome.Hash import SHA256
from Cryptodome.PublicKey import ECC
from Cryptodome.Signature import DSS


def main(action, key_path, output):
    key = ECC.import_key(Path(key_path).read_bytes())
    if key.curve != "NIST P-256":
        raise ValueError("DomC recovery requires an ECDSA P-256 key")
    if action == "public":
        x, y = key.pointQ.xy
        output.write_bytes(int(x).to_bytes(32, "big") + int(y).to_bytes(32, "big"))
        return
    if action != "sign" or not key.has_private():
        raise ValueError("Signing requires a private P-256 key")
    files = ("domd.Image", "domd.cpio.gz", "domd.dtb", "domu.bin", "domu.dtb")
    rows = ["APOLLO-XEN-RECOVERY 1\n"]
    for name in files:
        with (output / name).open("rb") as data:
            digest = hashlib.file_digest(data, "sha256").hexdigest()
        rows.append(f"{digest}  {name}\n")
    manifest = "".join(rows).encode("ascii")
    digest = SHA256.new(manifest)
    signature = DSS.new(key, "deterministic-rfc6979").sign(digest)
    DSS.new(key.public_key(), "fips-186-3").verify(digest, signature)
    (output / "manifest.sha256").write_bytes(manifest)
    (output / "manifest.sig").write_bytes(signature)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], Path(sys.argv[3]))
