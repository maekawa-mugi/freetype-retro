/****************************************************************************
 *
 * ftmmi_mask_retro.h
 *
 *   Shared pieces of the PS2 R5900 MMI row kernels (internal only).
 *
 * This file is part of the FreeType project, and may only be used,
 * modified, and distributed under the terms of the FreeType project
 * license, LICENSE.TXT.
 *
 */

#ifndef FTMMI_MASK_RETRO_H_
#define FTMMI_MASK_RETRO_H_

#if !defined( __mips__ ) || !defined( __GNUC__ )
#error "ftmmi_mask_retro.h requires GCC for the R5900"
#endif

/* The row kernels are top-level assembler functions, local to the file
 * that includes them.  Arguments are in $4..$7, results of 64-bit
 * arguments in one register (n32 ABI, 32-bit pointers); only caller-saved
 * registers, HI/LO and SA are clobbered.
 *
 *  - LQ/SQ only touch aligned quadwords that hold at least one byte of the
 *    row.  Bytes of such a quadword outside the row are written back
 *    unchanged.
 *  - A wide (MMI) operation and a load/store can issue in the same cycle,
 *    a wide operation and an ALU operation cannot without a stall, so
 *    loads and stores are interleaved with the wide operations.
 *  - No loop has six or fewer instructions unless its delay slot is a NOP
 *    (R5900 short-loop bug).
 *  - The three instructions before an MTSAB must not read SA (EE Core
 *    Instruction Set Manual, MTSAB).  Nothing is required after it.
 */
__asm__ (
  ".set push\n"
  ".set noreorder\n"
  ".set noat\n"
  "  .pushsection .rodata\n"
  /* entry k: bytes 0..k-1 are 00, bytes k..15 are ff (k = 0..16) */
  "ft_mmi_head_mask:\n"
  "    .set ft_mmi_k, 0\n"
  "    .rept 17\n"
  "      .set ft_mmi_j, 0\n"
  "      .rept 16\n"
  "        .if ft_mmi_j < ft_mmi_k\n"
  "          .byte 0\n"
  "        .else\n"
  "          .byte 0xff\n"
  "        .endif\n"
  "        .set ft_mmi_j, ft_mmi_j + 1\n"
  "      .endr\n"
  "      .set ft_mmi_k, ft_mmi_k + 1\n"
  "    .endr\n"
  "  .popsection\n"

  /* D, L, H, T for a row at $4 of $5 bytes: $4 = first quad, $8 = last quad,
   * $24 = head mask, $25 = tail mask.  Clobbers $1, $9. */
  ".macro FT_MMI_ROW_SETUP\n"
  "    addu    $8, $4, $5\n"
  "    addiu   $8, $8, -1\n"
  "    lui     $9, %hi(ft_mmi_head_mask)\n"
  "    andi    $1, $4, 15\n"
  "    addiu   $9, $9, %lo(ft_mmi_head_mask)\n"
  "    subu    $4, $4, $1\n"
  "    sll     $1, $1, 4\n"
  "    addu    $1, $1, $9\n"
  "    lq      $24, 0($1)\n"
  "    andi    $1, $8, 15\n"
  "    subu    $8, $8, $1\n"
  "    sll     $1, $1, 4\n"
  "    addu    $1, $1, $9\n"
  "    lq      $25, 16($1)\n"
  "    pnor    $25, $25, $0\n"
  ".endm\n"
  ".set pop\n" );

#endif /* FTMMI_MASK_RETRO_H_ */
