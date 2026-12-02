# LINUX.G3A — fx-CG50 Linux loader

Loads `VMLINUX.BIN` and `FXCG50.DTB` from the calculator's storage memory
into high DRAM, copies the kernel down to physical 0x0c001000, and enters
it at 0x8c002000 with `r4` = the DTB physical address.

This loader never writes NOR flash and never modifies the Casio OS.  If the
files are missing or invalid it shows an error and returns to the OS.  Once
Linux starts the Casio OS is no longer running; press the calculator's
RESTART button (back) to return to the stock OS.
