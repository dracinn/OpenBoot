# J313 fixture provenance

`adt.bin` in this directory is a sanitized ADT-shaped reconstruction produced from the target Mac's live macOS IODeviceTree (`ioreg -a -l -w0 -p IODeviceTree`) on 2026-12-09/10. It is not a byte-for-byte raw ADT capture. IORegistry metadata and obvious driver-inserted leaf nodes were omitted, and only byte-valued properties were preserved because ioreg does not expose original ADT wire types for every value.

Important live facts visible in this reconstruction include `/chosen/chip-id = 0x8103`, `/chosen/board-id = 0x26`, `/chosen/dram-base = 0x800000000` and `/chosen/dram-size = 0x200000000` (8 GiB). The Recovery `devicetree.img4` payload on this machine is a signed static template whose corresponding fields are zeroed, so it is not sufficient descriptor evidence by itself.

This fixture passed `tools/adtsan` sanitize, verify, check and audit locally. It must be replaced by a true raw runtime ADT capture when a supported capture path exists. Do not treat the fixture as proof that any hardware block works.
