"""Validate the six feature reports in a linked SMK application."""
def check_reports(image, pos, *, x51=True):
    sizes = {}
    depth = 0
    for _ in range(512):
        tag = image[pos]
        size = (0,1,2,4)[tag & 3]
        value = sum(image[pos+1+j] << (8*j) for j in range(size))
        pos += 1 + size
        if tag == 0x85:
            report = value
        elif tag == 0x75:
            bits = value
        elif tag == 0x95:
            count = value
        elif tag == 0xb1 and report >= 8:
            sizes[report] = sizes.get(report, 0) + bits*count
        elif tag == 0xa1:
            depth += 1
        elif tag == 0xc0:
            depth -= 1
            if not depth and 13 in sizes:
                break
    assert depth == 0 and sizes == dict(zip(range(8,14),[176,16,224,400,72,8]))
    print("Six LampArray feature report sizes match")
    # Separate top-level collection after LampArray, not a seventh feature.
    rgb = bytes.fromhex("06 51 ff 09 01 a1 01 85 0e 09 02 09 03 15 00 26 ff 00 75 08 95 02 81 02 c0")
    assert (image.tobinstr(start=pos, size=len(rgb)) == rgb) == x51, "X51 RGB input descriptor"
