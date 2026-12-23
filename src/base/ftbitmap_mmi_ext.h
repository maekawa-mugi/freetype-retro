/****************************************************************************
 *
 * ftbitmap_mmi_ext.h
 *
 *   MMI bitmap kernels without scalar edge loops: GRAY8 / MONO embolden
 *   and row OR, for any length and alignment (PS2 EE R5900).
 *
 * This file is part of the FreeType project, and may only be used,
 * modified, and distributed under the terms of the FreeType project
 * license, LICENSE.TXT.
 *
 */

#ifndef FTBITMAP_MMI_EXT_H_
#define FTBITMAP_MMI_EXT_H_

#include <freetype/internal/ftmmi_mask_retro.h>

extern void  ft_mmi_gray_embolden_1( FT_Byte*  p, FT_Int  n );
extern void  ft_mmi_gray_embolden_2( FT_Byte*  p, FT_Int  n );
extern void  ft_mmi_gray_embolden_3( FT_Byte*  p, FT_Int  n );
extern void  ft_mmi_gray_embolden_4( FT_Byte*  p, FT_Int  n );
extern void  ft_mmi_mono_embolden_1( FT_Byte*  p, FT_Int  n );
extern void  ft_mmi_mono_embolden_2( FT_Byte*  p, FT_Int  n );
extern void  ft_mmi_mono_embolden_3( FT_Byte*  p, FT_Int  n );
extern void  ft_mmi_mono_embolden_4( FT_Byte*  p, FT_Int  n );
extern void  ft_mmi_or_row( FT_Byte*  dst, const FT_Byte*  src, FT_Int  n );

__asm__ (
  ".set push\n"
  ".set noreorder\n"
  ".set noat\n"
  "  .pushsection .text\n"
  /* ------------------------------------------------------- GRAY8 embolden */
  /* rd = saturated sum of x and its s left neighbours.  xp/yp: previous quad
   * and its two-pixel sum.  Taps are doubled (1, then 2, then 4 pixels), so
   * strength 3 needs two funnel shifts and strength 4 three.
   * On entry the last three instructions must not be QFSRV when s > 1. */
  ".macro FT_MMI_GRAY_ONE s, rd, x, xp, y, yp, t\n"
  "  .if \\s > 1\n"
  "    mtsab   $0, 15\n"
  "  .endif\n"
  "    qfsrv   \\t, \\x, \\xp\n"
  "  .if \\s == 1\n"
  "    paddub  \\rd, \\x, \\t\n"
  "  .else\n"
  "    paddub  \\y, \\x, \\t\n"
  "    nop\n"
  "    nop\n"
  "    mtsab   $0, 14\n"
  "   .if \\s == 2\n"
  "    qfsrv   \\t, \\x, \\xp\n"
  "   .else\n"
  "    qfsrv   \\t, \\y, \\yp\n"
  "   .endif\n"
  "    paddub  \\rd, \\y, \\t\n"
  "   .if \\s == 4\n"
  "    nop\n"
  "    nop\n"
  "    mtsab   $0, 12\n"
  "    qfsrv   \\t, \\x, \\xp\n"
  "    paddub  \\rd, \\rd, \\t\n"
  "   .endif\n"
  "  .endif\n"
  ".endm\n"

  /* void ft_mmi_gray_embolden_<s>( FT_Byte* p, FT_Int n ) */
  ".macro FT_MMI_GRAY_EMBOLDEN s\n"
  "    .p2align 4\n"
  "    .ent    ft_mmi_gray_embolden_\\s\n"
  "ft_mmi_gray_embolden_\\s:\n"
  "    blez    $5, 9f\n"
  "     nop\n"
  "    FT_MMI_ROW_SETUP\n"
  "    lq      $12, 0($4)\n"
  "    mtsab   $0, 15\n"
  "    pand    $2, $12, $24\n"                /* pixels left of the row count as 0 */
  "    FT_MMI_GRAY_ONE \\s, $14, $2, $0, $10, $0, $13\n"
  "    bne     $4, $8, 1f\n"
  "     pxor   $14, $14, $12\n"
  "    pand    $24, $24, $25\n"
  "1:  pand    $14, $14, $24\n"
  "    por     $6, $2, $0\n"
  "    pxor    $14, $14, $12\n"
  "    por     $7, $10, $0\n"
  "    beq     $4, $8, 9f\n"
  "     sq     $14, 0($4)\n"
  "    subu    $5, $8, $4\n"
  "    srl     $5, $5, 4\n"
  "    addiu   $5, $5, -3\n"                  /* interior quads - 2 */
  "    bltz    $5, 3f\n"
  "     addiu  $4, $4, 16\n"
  "    .p2align 4\n"
  "2:\n"                                      /* two quads, SA shared */
  "    lq      $2, 0($4)\n"
  "  .if \\s > 1\n"
  "    mtsab   $0, 15\n"
  "  .endif\n"
  "    lq      $3, 16($4)\n"
  "    qfsrv   $12, $2, $6\n"
  "    addiu   $5, $5, -2\n"
  "    qfsrv   $13, $3, $2\n"
  "  .if \\s == 1\n"
  "    paddub  $14, $2, $12\n"
  "    por     $6, $3, $0\n"
  "    paddub  $15, $3, $13\n"
  "  .else\n"
  "    paddub  $10, $2, $12\n"
  "    paddub  $11, $3, $13\n"
  "    addiu   $4, $4, 32\n"
  "    mtsab   $0, 14\n"
  "   .if \\s == 2\n"
  "    qfsrv   $12, $2, $6\n"
  "    qfsrv   $13, $3, $2\n"
  "    paddub  $14, $10, $12\n"
  "    paddub  $15, $11, $13\n"
  "    por     $6, $3, $0\n"
  "   .else\n"
  "    qfsrv   $12, $10, $7\n"
  "    qfsrv   $13, $11, $10\n"
  "    paddub  $14, $10, $12\n"
  "    paddub  $15, $11, $13\n"
  "    por     $7, $11, $0\n"
  "    .if \\s == 4\n"
  "    mtsab   $0, 12\n"
  "    qfsrv   $12, $2, $6\n"
  "    qfsrv   $13, $3, $2\n"
  "    paddub  $14, $14, $12\n"
  "    paddub  $15, $15, $13\n"
  "    .endif\n"
  "    por     $6, $3, $0\n"
  "   .endif\n"
  "  .endif\n"
  "  .if \\s == 1\n"
  "    sq      $14, 0($4)\n"
  "    addiu   $4, $4, 32\n"
  "    bgez    $5, 2b\n"
  "     sq     $15, -16($4)\n"
  "  .else\n"
  "    sq      $14, -32($4)\n"
  "    bgez    $5, 2b\n"
  "     sq     $15, -16($4)\n"
  "  .endif\n"
  "3:\n"
  "    addiu   $5, $5, 1\n"
  "    bnez    $5, 4f\n"                      /* 0: one interior quad left */
  "     lq     $2, 0($4)\n"
  "    nop\n"
  "    FT_MMI_GRAY_ONE \\s, $14, $2, $6, $10, $7, $13\n"
  "    por     $6, $2, $0\n"
  "    por     $7, $10, $0\n"
  "    sq      $14, 0($4)\n"
  "    addiu   $4, $4, 16\n"
  "    lq      $2, 0($4)\n"
  "4:\n"
  "    nop\n"
  "    nop\n"
  "    FT_MMI_GRAY_ONE \\s, $14, $2, $6, $10, $7, $13\n"
  "    pxor    $14, $14, $2\n"
  "    pand    $14, $14, $25\n"
  "    pxor    $14, $14, $2\n"
  "    sq      $14, 0($4)\n"
  "9:\n"
  "    jr      $31\n"
  "     nop\n"
  "    .end    ft_mmi_gray_embolden_\\s\n"
  ".endm\n"

  "    FT_MMI_GRAY_EMBOLDEN 1\n"
  "    FT_MMI_GRAY_EMBOLDEN 2\n"
  "    FT_MMI_GRAY_EMBOLDEN 3\n"
  "    FT_MMI_GRAY_EMBOLDEN 4\n"

  /* -------------------------------------------------------- MONO embolden */
  /* Each byte is widened to (left neighbour << 8 | byte), so a plain halfword
   * shift carries bits across the byte boundary; the OR is doubled. */
  ".macro FT_MMI_MONO_ONE s, rd, x, xp, t, lo, hi\n"
  "    qfsrv   \\t, \\x, \\xp\n"              /* SA stays 15 for the whole row */
  "    pextlb  \\lo, \\t, \\x\n"
  "    pextub  \\hi, \\t, \\x\n"
  "    psrlh   \\t, \\lo, 1\n"
  "    por     \\lo, \\lo, \\t\n"
  "    psrlh   \\t, \\hi, 1\n"
  "    por     \\hi, \\hi, \\t\n"
  "  .if \\s > 1\n"
  "   .if \\s == 2\n"
  "    psrlh   \\t, \\lo, 1\n"
  "    por     \\lo, \\lo, \\t\n"
  "    psrlh   \\t, \\hi, 1\n"
  "    por     \\hi, \\hi, \\t\n"
  "   .else\n"
  "    psrlh   \\t, \\lo, 2\n"
  "    por     \\lo, \\lo, \\t\n"
  "    psrlh   \\t, \\hi, 2\n"
  "    por     \\hi, \\hi, \\t\n"
  "   .endif\n"
  "  .endif\n"
  "  .if \\s == 4\n"
  "    psrlh   \\t, \\lo, 1\n"
  "    por     \\lo, \\lo, \\t\n"
  "    psrlh   \\t, \\hi, 1\n"
  "    por     \\hi, \\hi, \\t\n"
  "  .endif\n"
  "    ppacb   \\rd, \\hi, \\lo\n"
  ".endm\n"

  /* void ft_mmi_mono_embolden_<s>( FT_Byte* p, FT_Int n ) */
  ".macro FT_MMI_MONO_EMBOLDEN s\n"
  "    .p2align 4\n"
  "    .ent    ft_mmi_mono_embolden_\\s\n"
  "ft_mmi_mono_embolden_\\s:\n"
  "    blez    $5, 9f\n"
  "     nop\n"
  "    FT_MMI_ROW_SETUP\n"
  "    mtsab   $0, 15\n"
  "    lq      $12, 0($4)\n"
  "    pand    $6, $12, $24\n"
  "    FT_MMI_MONO_ONE \\s, $14, $6, $0, $13, $10, $11\n"
  "    bne     $4, $8, 1f\n"
  "     pxor   $14, $14, $12\n"
  "    pand    $24, $24, $25\n"
  "1:  pand    $14, $14, $24\n"
  "    pxor    $14, $14, $12\n"
  "    beq     $4, $8, 9f\n"
  "     sq     $14, 0($4)\n"
  "    addiu   $4, $4, 16\n"
  "    beq     $4, $8, 3f\n"
  "     lq     $2, 0($4)\n"
  "    .p2align 4\n"
  "2:\n"
  "    FT_MMI_MONO_ONE \\s, $14, $2, $6, $13, $10, $11\n"
  "    addiu   $4, $4, 16\n"
  "    por     $6, $2, $0\n"
  "    lq      $2, 0($4)\n"
  "    bne     $4, $8, 2b\n"
  "     sq     $14, -16($4)\n"
  "3:\n"
  "    FT_MMI_MONO_ONE \\s, $14, $2, $6, $13, $10, $11\n"
  "    pxor    $14, $14, $2\n"
  "    pand    $14, $14, $25\n"
  "    pxor    $14, $14, $2\n"
  "    sq      $14, 0($4)\n"
  "9:\n"
  "    jr      $31\n"
  "     nop\n"
  "    .end    ft_mmi_mono_embolden_\\s\n"
  ".endm\n"

  "    FT_MMI_MONO_EMBOLDEN 1\n"
  "    FT_MMI_MONO_EMBOLDEN 2\n"
  "    FT_MMI_MONO_EMBOLDEN 3\n"
  "    FT_MMI_MONO_EMBOLDEN 4\n"

  /* --------------------------------------------------------------- row OR */
  /* void ft_mmi_or_row( FT_Byte* dst, const FT_Byte* src, FT_Int n )
   * Any relative alignment: src is streamed through the funnel shifter. */
  "    .p2align 4\n"
  "    .ent    ft_mmi_or_row\n"
  "ft_mmi_or_row:\n"
  "    blez    $6, 9f\n"
  "     addu   $13, $5, $6\n"
  "    addiu   $13, $13, -1\n"
  "    srl     $13, $13, 4\n"
  "    sll     $13, $13, 4\n"                 /* last src quad */
  "    por     $12, $5, $0\n"                 /* src */
  "    andi    $1, $4, 15\n"
  "    subu    $7, $5, $1\n"                  /* src byte that lands on dst quad byte 0 */
  "    por     $5, $6, $0\n"
  "    FT_MMI_ROW_SETUP\n"
  "    mtsab   $7, 0\n"
  "    srl     $12, $12, 4\n"
  "    sll     $12, $12, 4\n"                 /* first src quad */
  "    srl     $7, $7, 4\n"
  "    sll     $7, $7, 4\n"
  "    addiu   $7, $7, 16\n"
  "    lq      $14, 0($12)\n"
  "    sltu    $1, $13, $7\n"
  "    por     $9, $7, $0\n"
  "    movn    $9, $13, $1\n"
  "    lq      $15, 0($9)\n"
  "    lq      $3, 0($4)\n"
  "    qfsrv   $2, $15, $14\n"
  "    pand    $2, $2, $24\n"
  "    bne     $4, $8, 1f\n"
  "     nop\n"
  "    pand    $2, $2, $25\n"
  "    por     $3, $3, $2\n"
  "    jr      $31\n"
  "     sq     $3, 0($4)\n"
  "1:\n"
  "    por     $3, $3, $2\n"
  "    sq      $3, 0($4)\n"
  "    subu    $5, $8, $4\n"
  "    srl     $5, $5, 4\n"
  "    addiu   $5, $5, -5\n"                  /* interior quads - 4 */
  "    bltz    $5, 3f\n"
  "     addiu  $4, $4, 16\n"
  "    .p2align 4\n"
  "2:\n"
  "    lq      $2, 16($7)\n"
  "    lq      $3, 32($7)\n"
  "    qfsrv   $14, $2, $15\n"
  "    lq      $6, 48($7)\n"
  "    qfsrv   $2, $3, $2\n"
  "    lq      $15, 64($7)\n"
  "    qfsrv   $3, $6, $3\n"
  "    lq      $9, 0($4)\n"
  "    qfsrv   $6, $15, $6\n"
  "    lq      $10, 16($4)\n"
  "    por     $14, $14, $9\n"
  "    lq      $11, 32($4)\n"
  "    por     $2, $2, $10\n"
  "    lq      $12, 48($4)\n"
  "    por     $3, $3, $11\n"
  "    sq      $14, 0($4)\n"
  "    por     $6, $6, $12\n"
  "    sq      $2, 16($4)\n"
  "    addiu   $5, $5, -4\n"
  "    sq      $3, 32($4)\n"
  "    addiu   $7, $7, 64\n"
  "    addiu   $4, $4, 64\n"
  "    bgez    $5, 2b\n"
  "     sq     $6, -16($4)\n"
  "3:\n"
  "    addiu   $5, $5, 4\n"
  "    beqz    $5, 5f\n"
  "     nop\n"
  "4:\n"
  "    lq      $2, 16($7)\n"
  "    lq      $3, 0($4)\n"
  "    qfsrv   $14, $2, $15\n"
  "    addiu   $7, $7, 16\n"
  "    por     $14, $14, $3\n"
  "    addiu   $5, $5, -1\n"
  "    por     $15, $2, $0\n"
  "    addiu   $4, $4, 16\n"
  "    bnez    $5, 4b\n"
  "     sq     $14, -16($4)\n"
  "5:\n"
  "    addiu   $7, $7, 16\n"
  "    sltu    $1, $13, $7\n"
  "    movn    $7, $13, $1\n"
  "    lq      $2, 0($7)\n"
  "    lq      $3, 0($4)\n"
  "    qfsrv   $14, $2, $15\n"
  "    pand    $14, $14, $25\n"
  "    por     $14, $14, $3\n"
  "    sq      $14, 0($4)\n"
  "9:\n"
  "    jr      $31\n"
  "     nop\n"
  "    .end    ft_mmi_or_row\n"
  "  .popsection\n"
  ".set pop\n" );

static void
ft_bitmap_mmi_gray_embolden_row( FT_Byte*  p,
                                FT_Int    n,
                                FT_Int    strength )
{
  switch ( strength )
  {
  case 1:  ft_mmi_gray_embolden_1( p, n ); break;
  case 2:  ft_mmi_gray_embolden_2( p, n ); break;
  case 3:  ft_mmi_gray_embolden_3( p, n ); break;
  default: ft_mmi_gray_embolden_4( p, n ); break;
  }
}


static void
ft_bitmap_mmi_mono_embolden_row( FT_Byte*  p,
                                FT_Int    n,
                                FT_Int    strength )
{
  switch ( strength )
  {
  case 1:  ft_mmi_mono_embolden_1( p, n ); break;
  case 2:  ft_mmi_mono_embolden_2( p, n ); break;
  case 3:  ft_mmi_mono_embolden_3( p, n ); break;
  default: ft_mmi_mono_embolden_4( p, n ); break;
  }
}

/* Everything 16-byte aligned: no edges and no funnel shift needed.  This
 * is the one shape where the general kernel lost on hardware.
 */
static void
ft_bitmap_mmi_or_row_aligned( FT_Byte*        dst,
                              const FT_Byte*  src,
                              FT_Int          n )
{
  FT_UInt         blocks = (FT_UInt)n >> 6;
  FT_ULong        d0, d1, d2, d3, s0, s1, s2, s3;
  FT_Byte*        dp = dst;
  const FT_Byte*  sp = src;


  __asm__ volatile (
    ".set push\n\t" ".set noreorder\n\t"
    "1:\n\t"
    "lq     %0, 0(%9)\n\t"
    "lq     %4, 0(%10)\n\t"
    "lq     %1, 16(%9)\n\t"
    "lq     %5, 16(%10)\n\t"
    "lq     %2, 32(%9)\n\t"
    "lq     %6, 32(%10)\n\t"
    "lq     %3, 48(%9)\n\t"
    "lq     %7, 48(%10)\n\t"
    "por    %0, %0, %4\n\t"
    "por    %1, %1, %5\n\t"
    "sq     %0, 0(%9)\n\t"
    "por    %2, %2, %6\n\t"
    "sq     %1, 16(%9)\n\t"
    "por    %3, %3, %7\n\t"
    "addiu  %8, %8, -1\n\t"
    "sq     %2, 32(%9)\n\t"
    "addiu  %9, %9, 64\n\t"
    "addiu  %10, %10, 64\n\t"
    "bgtz   %8, 1b\n\t"
    "sq     %3, -16(%9)\n\t"
    ".set pop\n\t"
    : "=&r" ( d0 ), "=&r" ( d1 ), "=&r" ( d2 ), "=&r" ( d3 ),
      "=&r" ( s0 ), "=&r" ( s1 ), "=&r" ( s2 ), "=&r" ( s3 ),
      "+r" ( blocks ), "+r" ( dp ), "+r" ( sp )
    :
    : "memory" );

  for ( n &= 63; n > 0; n -= 16, dp += 16, sp += 16 )
    __asm__ volatile ( "lq  %0, 0(%2)\n\t"
                       "lq  %1, 0(%3)\n\t"
                       "por %0, %0, %1\n\t"
                       "sq  %0, 0(%2)\n\t"
                       : "=&r" ( d0 ), "=&r" ( s0 )
                       : "r" ( dp ), "r" ( sp )
                       : "memory" );
}


static void
ft_bitmap_mmi_or_row_any( FT_Byte*        dst,
                          const FT_Byte*  src,
                          FT_Int          n )
{
  if ( n >= 64 && !( ( (FT_ULong)dst | (FT_ULong)src | (FT_ULong)n ) & 15 ) )
    ft_bitmap_mmi_or_row_aligned( dst, src, n );
  else
    ft_mmi_or_row( dst, src, n );
}

#endif /* FTBITMAP_MMI_EXT_H_ */
