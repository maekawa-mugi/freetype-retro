/****************************************************************************
 *
 * ftbitmap_blend_mmi.h
 *
 *   Optional PS2 R5900 MMI FT_Bitmap_Blend row kernel.
 *   Included internally by ftbitmap.c, not a public API.
 *
 * This file is part of the FreeType project, and may only be used,
 * modified, and distributed under the terms of the FreeType project
 * license, LICENSE.TXT.
 *
 */

#ifndef FTBITMAP_BLEND_MMI_H_
#define FTBITMAP_BLEND_MMI_H_

#if !defined( __mips__ ) || !defined( __GNUC__ )
#error "FT_CONFIG_OPTION_MMI_BLEND requires R5900/GCC MMI support"
#endif

/* Per-call constants, as halfwords: alpha x8, (blue, red) x4 and
 * (green, 255) x4.
 */
typedef struct  FT_MMI_Blend_Color_
{
  FT_UInt32  w[12];

} __attribute__(( aligned( 16 ) )) FT_MMI_Blend_Color;

extern void  ft_mmi_blend_row_0( FT_Byte*  dst, const FT_Byte*  cov,
                                 FT_UInt  n, const void*  color );
extern void  ft_mmi_blend_row_1( FT_Byte*  dst, const FT_Byte*  cov,
                                 FT_UInt  n, const void*  color );

__asm__ (
  ".set push\n"
  ".set noreorder\n"
  ".set noat\n"
  "  .pushsection .text\n"
  /* ---------------------------------------------------------- BGRA blend */
  /* x = floor( x / 255 ), exact for 0 <= x <= 65025, eight halfwords */
  ".macro FT_MMI_DIV255 x, t\n"
  "    psrlh   \\t, \\x, 8\n"
  "    paddh   \\x, \\x, $15\n"
  "    paddh   \\x, \\x, \\t\n"
  "    psrlh   \\x, \\x, 8\n"
  ".endm\n"
  /* same, quotient left in the high byte of each halfword */
  ".macro FT_MMI_DIV255H x, t\n"
  "    psrlh   \\t, \\x, 8\n"
  "    paddh   \\x, \\x, $15\n"
  "    paddh   \\x, \\x, \\t\n"
  "    pand    \\x, \\x, $10\n"
  ".endm\n"

  /* void ft_mmi_blend_row_<opaque>( FT_Byte* dst, const FT_Byte* cov,
   *                              FT_UInt n, const void* ctx )
   * dst is 4-byte aligned, n > 0.  ctx: alpha x8, (B,R) x4, (G,255) x4, all
   * halfwords.  Coverage outside the row is treated as 0, which is an exact
   * identity on dst, so there are no scalar edge loops.  No table. */
  ".macro FT_MMI_BLEND_ROW opaque\n"
  "    .p2align 4\n"
  "    .ent    ft_mmi_blend_row_\\opaque\n"
  "ft_mmi_blend_row_\\opaque:\n"
  "    andi    $8, $4, 15\n"
  "    addu    $6, $5, $6\n"                  /* end of coverage */
  "    lq      $3, 0($7)\n"
  "    subu    $4, $4, $8\n"
  "    lq      $12, 16($7)\n"
  "    srl     $8, $8, 2\n"
  "    lq      $13, 32($7)\n"
  "    pnor    $14, $0, $0\n"
  "    psrlh   $15, $14, 15\n"                /* 0001 */
  "    por     $11, $5, $0\n"
  "    psllh   $10, $14, 8\n"                 /* ff00 */
  "    subu    $5, $5, $8\n"
  "    psrlh   $14, $14, 8\n"                 /* 00ff */
  "    bnez    $8, 5f\n"                      /* first quad starts before the row */
  "     addiu  $7, $6, -4\n"
  "    sltu    $1, $7, $5\n"
  "    bnez    $1, 4f\n"
  "     nop\n"
  "    .p2align 4\n"
  "1:\n"
  "    lwr     $2, 0($5)\n"
  "    lwl     $2, 3($5)\n"
  "2:\n"
  "    beqz    $2, 3f\n"                      /* uncovered: nothing to do */
  "     addiu  $5, $5, 4\n"
  "    pextlb  $2, $0, $2\n"
  "    lq      $25, 0($4)\n"
  "    pextlh  $2, $2, $2\n"
  "  .if \\opaque == 0\n"
  "    pmulth  $0, $2, $3\n"
  "    pand    $8, $25, $14\n"
  "    psrlh   $25, $25, 8\n"
  "    pmfhl.lh $2\n"
  "    FT_MMI_DIV255  $2, $9\n"
  "    pmulth  $0, $2, $12\n"
  "    pxor    $9, $2, $14\n"                 /* 255 - fa */
  "  .else\n"
  "    pmulth  $0, $2, $12\n"
  "    pand    $8, $25, $14\n"
  "    psrlh   $25, $25, 8\n"
  "    pxor    $9, $2, $14\n"
  "  .endif\n"
  "    pmfhl.lh $24\n"
  "    pmulth  $0, $2, $13\n"
  "    FT_MMI_DIV255  $24, $2\n"
  "    pmfhl.lh $1\n"
  "    pmulth  $0, $8, $9\n"
  "    FT_MMI_DIV255H $1, $2\n"
  "    pmfhl.lh $8\n"
  "    pmulth  $0, $25, $9\n"
  "    FT_MMI_DIV255  $8, $2\n"
  "    pmfhl.lh $25\n"
  "    por     $24, $24, $1\n"
  "    FT_MMI_DIV255H $25, $2\n"
  "    paddb   $24, $24, $8\n"
  "    paddb   $24, $24, $25\n"
  "    sq      $24, 0($4)\n"
  "3:\n"
  "    sltu    $1, $7, $5\n"
  "    beqz    $1, 1b\n"
  "     addiu  $4, $4, 16\n"
  "4:\n"
  /* fewer than four pixels left */
  "    sltu    $1, $5, $6\n"
  "    beqz    $1, 9f\n"
  "5:\n"
  "     addiu  $8, $0, 3\n"
  "    por     $2, $0, $0\n"
  "6:\n"                                      /* gather in-range coverage bytes */
  "    addu    $9, $5, $8\n"
  "    sltu    $1, $9, $6\n"
  "    beqz    $1, 7f\n"
  "     sll    $2, $2, 8\n"
  "    sltu    $1, $9, $11\n"
  "    bnez    $1, 7f\n"
  "     nop\n"
  "    lbu     $1, 0($9)\n"
  "    or      $2, $2, $1\n"
  "7:\n"
  "    bnez    $8, 6b\n"
  "     addiu  $8, $8, -1\n"
  "    b       2b\n"
  "     nop\n"
  "9:\n"
  "    jr      $31\n"
  "     nop\n"
  "    .end    ft_mmi_blend_row_\\opaque\n"
  ".endm\n"

  "    FT_MMI_BLEND_ROW 0\n"
  "    FT_MMI_BLEND_ROW 1\n"
  "  .popsection\n"
  ".set pop\n" );

static void
ft_bitmap_mmi_blend_prepare( FT_MMI_Blend_Color*  t,
                             FT_Color             color )
{
  FT_UInt  i;


  for ( i = 0; i < 4; i++ )
  {
    t->w[i]     = color.alpha * 0x10001U;
    t->w[4 + i] = color.blue | ( (FT_UInt32)color.red << 16 );
    t->w[8 + i] = color.green | ( 255U << 16 );
  }
}


/* `dst' must be 4-byte aligned. */
static void
ft_bitmap_mmi_blend_row( FT_Byte*                   dst,
                         const FT_Byte*             coverage,
                         FT_UInt                    width,
                         const FT_MMI_Blend_Color*  t )
{
  if ( !width )
    return;

  if ( t->w[0] == 0xFF00FFU )
    ft_mmi_blend_row_1( dst, coverage, width, t );
  else
    ft_mmi_blend_row_0( dst, coverage, width, t );
}

#endif /* FTBITMAP_BLEND_MMI_H_ */
