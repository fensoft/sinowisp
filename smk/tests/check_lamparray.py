"""Verify linked applications before publishing the LampArray artifact."""
import re
import shutil
import sys
from pathlib import Path

from intelhex import IntelHex
from lamp_reports import check_reports
from check_zero_x51 import check_zero
from check_apayado_k61 import check_k61

build = Path(sys.argv[1])
out = build / "lamparray"
out.mkdir(exist_ok=True)
expected = {
    "ciy-x77_default": 87, "ciy-x77_iso": 88, "ciy-x77_x51": 87,
    "nuphy-air60_default": 64, "eyooso-z11_default": 61,
    "genesis-thor-300_default": 87,
    "zero-x51_default": 87,
    "apayado-k61_default": 61,
}
verified = set()
for path in sorted(build.glob("*_smk.hex")):
    name = path.name.removesuffix("_smk.hex")
    if name == "example_default":
        continue  # Template with no lighting driver.
    symbols = path.with_suffix(".map").read_text()
    image = IntelHex(str(path))
    print(name)
    assert re.search(r"\s_lamp_get\s", symbols), name
    desc = re.search(r"C:\s+([0-9A-Fa-f]+)\s+_hid_report_desc_extra\s", symbols)
    assert desc, name
    check_reports(image, int(desc[1], 16), x51=name == "ciy-x77_x51")
    if name == "zero-x51_default":
        check_zero(path)
    if name == "apayado-k61_default":
        check_k61(path)
    if name != "ciy-x77_x51":
        header = (build / f"{name}_lamp_cells.h").read_text()
        cells = bytes(map(int, re.search(r"\{([0-9,]+)\}", header)[1].split(",")))
        assert len(cells) == expected.get(name, len(cells)), name
        assert cells in image.tobinstr(), name
    verified.add(name)
    shutil.copyfile(path, out / f"{name}_lamparray.hex")
assert expected.keys() <= verified, expected.keys() - verified
