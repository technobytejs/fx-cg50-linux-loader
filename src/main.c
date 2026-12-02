// SPDX-License-Identifier: GPL-2.0-only
/*
 * LINUX.G3A — load Linux on the Casio fx-CG50 from the calculator's own
 * storage memory.
 *
 * VMLINUX.BIN is read into the high-DRAM area the OS never touches
 * (0x0c4e0000+), FXCG50.DTB is read to 0x0c7f0000, and the kernel is then
 * copied down to its linked physical address 0x0c001000 and entered at
 * 0x8c002000 with r4 = the DTB physical address.
 *
 * Nothing is written to NOR flash, and the Casio OS is left intact: if a
 * file is missing or the image is bad, the loader reports it and returns.
 * Once Linux starts, press the calculator's RESTART button to return to the
 * stock OS.
 */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/bfile.h>
#include <stdint.h>
#include <string.h>

#define KERNEL_SRC	0x8c4e0000u
#define KERNEL_MAX	0x00300000u		/* 0x0c4e0000..0x0c7e0000 */
#define DTB_SRC		0x8c7f0000u
#define DTB_PHYS	0x0c7f0000u
#define KERNEL_PHYS	0x8c001000u

static uint8_t chunk[0x10000];

extern void linux_copy_and_jump(uint32_t src, uint32_t dst, uint32_t words,
				uint32_t dtb);

static void say(const char *line1, const char *line2)
{
	dclear(C_WHITE);
	dtext(4, 20, C_BLACK, line1);
	if (line2)
		dtext(4, 40, C_BLACK, line2);
	dupdate();
}

static void fail(const char *line1, const char *line2)
{
	say(line1, line2);
	for (;;) {
		key_event_t ev = getkey();
		if (ev.key == KEY_EXIT || ev.key == KEY_ACON)
			break;
	}
}

/*
 * Read a whole file through BFile in 64 KiB chunks.  The destination is a
 * P1 address in the high-DRAM staging area; the add-in runs privileged, so
 * ordinary stores to P1 work.  Returns the file size or a negative error.
 */
static int read_file(const uint16_t *path, uint32_t dst, uint32_t max,
		     uint32_t *size)
{
	int fd = BFile_Open(path, BFile_ReadOnly);
	uint32_t off = 0;

	if (fd < 0)
		return fd;

	for (;;) {
		int n = BFile_Read(fd, chunk, sizeof chunk, off);

		if (n < 0) {
			BFile_Close(fd);
			return n;
		}
		if (n == 0)
			break;
		if (off + (uint32_t)n > max) {
			BFile_Close(fd);
			return -10;
		}
		memcpy((void *)(dst + off), chunk, n);
		off += n;
	}
	BFile_Close(fd);
	*size = off;
	return 0;
}

static void stop_os_hardware(void)
{
	volatile uint8_t *imr = (volatile uint8_t *)0xa4080080;
	volatile uint16_t *ipr = (volatile uint16_t *)0xa4080000;
	int i;

	__asm__ volatile("stc sr, r0\n\t"
			 "or #0xf0, r0\n\t"
			 "ldc r0, sr" ::: "r0");

	/* Mask every INTC source and clear its priority field. */
	for (i = 0; i < 13; i++)
		imr[i * 4] = 0xff;
	for (i = 0; i < 12; i++)
		ipr[i * 2] = 0;

	/* Stop the TMU, ETMU and the OS's periph timer; stop the WDT. */
	*(volatile uint16_t *)0xa4490004 = 0;
	for (i = 0; i < 6; i++)
		*(volatile uint8_t *)(0xa44d0030 + 0x20 * i) = 0;
	*(volatile uint16_t *)0xa461008c = 0;
	*(volatile uint16_t *)0xfe008060 = 0;
	*(volatile uint16_t *)0xa4520000 = 0x5a00;
	*(volatile uint16_t *)0xa4520004 = 0xa504;

	__asm__ volatile("synco" ::: "memory");
}

int main(void)
{
	static const uint16_t kernel_path[] = u"\\\\fls0\\VMLINUX.BIN";
	static const uint16_t dtb_path[] = u"\\\\fls0\\FXCG50.DTB";
	uint32_t kernel_size = 0, dtb_size = 0;
	int rc;

	say("Linux loader", "reading VMLINUX.BIN ...");
	rc = read_file(kernel_path, KERNEL_SRC, KERNEL_MAX, &kernel_size);
	if (rc < 0) {
		fail("cannot read VMLINUX.BIN", "copy it to the storage root");
		return 1;
	}
	if (kernel_size < 0x100000) {
		fail("VMLINUX.BIN too small", "expected a flat vmlinux.bin");
		return 1;
	}

	say("Linux loader", "reading FXCG50.DTB ...");
	rc = read_file(dtb_path, DTB_SRC, 0x1000, &dtb_size);
	if (rc < 0 || dtb_size < 8) {
		fail("cannot read FXCG50.DTB", "copy it to the storage root");
		return 1;
	}
	if (*(volatile uint32_t *)DTB_SRC != 0xd00dfeedu) {
		fail("FXCG50.DTB is not a DTB", "bad magic");
		return 1;
	}

	say("Starting Linux ...", "do not press keys");
	stop_os_hardware();
	linux_copy_and_jump(KERNEL_SRC, KERNEL_PHYS,
			    (kernel_size + 3) / 4, DTB_PHYS);
	return 0;
}
