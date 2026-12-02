/* SPDX-License-Identifier: GPL-2.0-only
 *
 * Copy the kernel down to its linked physical address and enter it.
 * The source is the high-DRAM staging area at 0x8c4e0000; the destination
 * is 0x8c001000, so a forward copy is safe (dest < src).  This routine runs
 * from the add-in's flash mapping, not from anything being overwritten.
 *
 * r4 = source, r5 = destination, r6 = words, r7 = DTB physical address.
 */
	.section .text
	.global _linux_copy_and_jump
	.type _linux_copy_and_jump, @function
_linux_copy_and_jump:
	mov.l	.Lnewsp, r15
1:	mov.l	@r4+, r0
	mov.l	r0, @r5
	add	#4, r5
	dt	r6
	bf	1b
	mov	r7, r4
	mov.l	.Lentry, r0
	jmp	@r0
	 nop
	.align 2
.Lnewsp:	.long	0x8c4d0000
.Lentry:	.long	0x8c002000
	.size _linux_copy_and_jump, .-_linux_copy_and_jump

	.section .note.GNU-stack,"",@progbits
