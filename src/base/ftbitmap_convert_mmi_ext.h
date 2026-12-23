/****************************************************************************
 *
 * ftbitmap_convert_mmi_ext.h
 *
 *   Table-free MMI expansion of MONO, GRAY2 and GRAY4 rows to GRAY for
 *   any alignment of source and destination (PS2 EE R5900).
 *
 * This file is part of the FreeType project, and may only be used,
 * modified, and distributed under the terms of the FreeType project
 * license, LICENSE.TXT.
 *
 */

#ifndef FTBITMAP_CONVERT_MMI_EXT_H_
#define FTBITMAP_CONVERT_MMI_EXT_H_

#if !defined( __mips__ ) || !defined( __GNUC__ )
#error "FT_CONFIG_OPTION_MMI_BITMAP_CONVERT requires GCC-compatible R5900 MMI"
#endif

extern void  ft_mmi_convert_1( const FT_Byte*  src, FT_Byte*  dst, FT_UInt  w );
extern void  ft_mmi_convert_2( const FT_Byte*  src, FT_Byte*  dst, FT_UInt  w );
extern void  ft_mmi_convert_4( const FT_Byte*  src, FT_Byte*  dst, FT_UInt  w );

__asm__ (
  ".set push\n"
  ".set noreorder\n"
  ".set noat\n"
  "  .pushsection .rodata\n"
  "    .p2align 6\n"
  "ft_mmi_mono_const:\n"
  "    .byte 0x80,0x40,0x20,0x10,8,4,2,1,0x80,0x40,0x20,0x10,8,4,2,1\n"
  "    .fill 16, 1, 1\n"
  "ft_mmi_gray_const:\n"
  "    .fill 16, 1, 0x0f\n"
  "    .fill 16, 1, 0x03\n"
  "  .popsection\n"

  "  .pushsection .text\n"
  /* ----------------------------------------- MONO / GRAY2 / GRAY4 -> GRAY */
  /* EXPAND_<bits>: packed source in $2 -> 32 pixels in $8 (first), $9 */
  ".macro FT_MMI_EXPAND_1\n"
  "    pextlb  $2, $2, $2\n"
  "    pextlh  $2, $2, $2\n"
  "    pextlw  $8, $2, $2\n"
  "    pextuw  $9, $2, $2\n"
  "    pand    $8, $8, $10\n"
  "    pand    $9, $9, $10\n"
  "    pceqb   $8, $8, $10\n"
  "    pceqb   $9, $9, $10\n"
  "    pand    $8, $8, $11\n"
  "    pand    $9, $9, $11\n"
  ".endm\n"
  ".macro FT_MMI_NIBBLES\n"
  "    psrlh   $3, $2, 4\n"
  "    pand    $2, $2, $10\n"
  "    pand    $3, $3, $10\n"
  ".endm\n"
  ".macro FT_MMI_EXPAND_2\n"
  "    FT_MMI_NIBBLES\n"
  "    pextlb  $2, $2, $3\n"
  "    psrlh   $3, $2, 2\n"
  "    pand    $2, $2, $11\n"
  "    pand    $3, $3, $11\n"
  "    pextlb  $8, $2, $3\n"
  "    pextub  $9, $2, $3\n"
  ".endm\n"
  ".macro FT_MMI_EXPAND_4\n"
  "    FT_MMI_NIBBLES\n"
  "    pextlb  $8, $2, $3\n"
  "    pextub  $9, $2, $3\n"
  ".endm\n"
  ".macro FT_MMI_LOAD_1\n"
  "    lwr     $2, 0($4)\n"
  "    lwl     $2, 3($4)\n"
  ".endm\n"
  ".macro FT_MMI_LOAD_2\n"
  "    ldr     $2, 0($4)\n"
  "    ldl     $2, 7($4)\n"
  ".endm\n"
  ".macro FT_MMI_LOAD_4\n"
  "    ldr     $2, 0($4)\n"
  "    ldl     $2, 7($4)\n"
  "    ldr     $3, 8($4)\n"
  "    ldl     $3, 15($4)\n"
  "    pcpyld  $2, $3, $2\n"
  ".endm\n"

  /* void ft_mmi_convert_<bits>( const FT_Byte* src, FT_Byte* dst, FT_UInt w )
   * Any alignment of src and dst. */
  ".macro FT_MMI_CONVERT bits, const, round, shift\n"
  "    .p2align 4\n"
  "    .ent    ft_mmi_convert_\\bits\n"
  "ft_mmi_convert_\\bits:\n"
  "    lui     $2, %hi(\\const)\n"
  "    addiu   $2, $2, %lo(\\const)\n"
  "    lq      $10, 0($2)\n"
  "    andi    $1, $5, 15\n"
  "    lq      $11, 16($2)\n"
  "    addiu   $6, $6, -32\n"
  "    bltz    $6, 3f\n"
  "     nop\n"
  "    bnez    $1, 2f\n"
  "     nop\n"
  "    .p2align 4\n"
  "1:\n"                                      /* aligned destination */
  "    FT_MMI_LOAD_\\bits\n"
  "    addiu   $4, $4, 4 * \\bits\n"
  "    addiu   $6, $6, -32\n"
  "    FT_MMI_EXPAND_\\bits\n"
  "    addiu   $5, $5, 32\n"
  "    sq      $8, -32($5)\n"
  "    bgez    $6, 1b\n"
  "     sq     $9, -16($5)\n"
  "    b       3f\n"
  "     nop\n"
  "    .p2align 4\n"
  "2:\n"                                      /* unaligned destination */
  "    FT_MMI_LOAD_\\bits\n"
  "    addiu   $4, $4, 4 * \\bits\n"
  "    addiu   $6, $6, -32\n"
  "    FT_MMI_EXPAND_\\bits\n"
  "    sdr     $8, 0($5)\n"
  "    pcpyud  $2, $8, $0\n"
  "    sdl     $8, 7($5)\n"
  "    pcpyud  $3, $9, $0\n"
  "    sdr     $2, 8($5)\n"
  "    sdl     $2, 15($5)\n"
  "    sdr     $9, 16($5)\n"
  "    sdl     $9, 23($5)\n"
  "    sdr     $3, 24($5)\n"
  "    sdl     $3, 31($5)\n"
  "    bgez    $6, 2b\n"
  "     addiu  $5, $5, 32\n"
  "3:\n"
  "    addiu   $6, $6, 32\n"                  /* 0..31 pixels left */
  "    blez    $6, 9f\n"
  "     addiu  $1, $6, \\round\n"
  "    srl     $1, $1, \\shift\n"             /* source bytes left, >= 1 */
  "    addu    $1, $1, $4\n"
  "    addiu   $1, $1, -1\n"
  "    srl     $1, $1, 4\n"
  "    sll     $1, $1, 4\n"
  "    srl     $2, $4, 4\n"
  "    sll     $2, $2, 4\n"
  "    mtsab   $4, 0\n"
  "    lq      $3, 0($1)\n"
  "    lq      $2, 0($2)\n"
  "    qfsrv   $2, $3, $2\n"                  /* only quads holding wanted bytes */
  "    FT_MMI_EXPAND_\\bits\n"
  "    andi    $1, $6, 16\n"
  "    beqz    $1, 4f\n"
  "     andi   $1, $6, 8\n"
  "    pcpyud  $2, $8, $0\n"
  "    sdr     $8, 0($5)\n"
  "    sdl     $8, 7($5)\n"
  "    por     $8, $9, $0\n"
  "    sdr     $2, 8($5)\n"
  "    sdl     $2, 15($5)\n"
  "    addiu   $5, $5, 16\n"
  "4:\n"
  "    beqz    $1, 5f\n"
  "     andi   $1, $6, 4\n"
  "    sdr     $8, 0($5)\n"
  "    sdl     $8, 7($5)\n"
  "    pcpyud  $8, $8, $0\n"
  "    addiu   $5, $5, 8\n"
  "5:\n"
  "    beqz    $1, 6f\n"
  "     andi   $1, $6, 2\n"
  "    swr     $8, 0($5)\n"
  "    swl     $8, 3($5)\n"
  "    dsrl32  $8, $8, 0\n"
  "    addiu   $5, $5, 4\n"
  "6:\n"
  "    beqz    $1, 7f\n"
  "     andi   $1, $6, 1\n"
  "    sb      $8, 0($5)\n"
  "    dsrl    $8, $8, 8\n"
  "    sb      $8, 1($5)\n"
  "    dsrl    $8, $8, 8\n"
  "    addiu   $5, $5, 2\n"
  "7:\n"
  "    bnez    $1, 8f\n"
  "     nop\n"
  "9:\n"
  "    jr      $31\n"
  "     nop\n"
  "8:\n"
  "    jr      $31\n"
  "     sb     $8, 0($5)\n"
  "    .end    ft_mmi_convert_\\bits\n"
  ".endm\n"

  "    FT_MMI_CONVERT 1, ft_mmi_mono_const, 7, 3\n"
  "    FT_MMI_CONVERT 2, ft_mmi_gray_const, 3, 2\n"
  "    FT_MMI_CONVERT 4, ft_mmi_gray_const, 1, 1\n"
  "  .popsection\n"
  ".set pop\n" );

static const FT_Byte ft_mmi_bitmask16[16] __attribute__(( aligned( 16 ) )) = {
  0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01,
  0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01
};
static const FT_Byte ft_mmi_one16[16] __attribute__(( aligned( 16 ) )) = {
  1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
};

#define FT_MMI_X_MONO_VEC( V, OFF )                    \
  "pand    %10, " #V ", %8\n\t"                   \
  "pceqb   %10, %10, %8\n\t"                      \
  "pand    %10, %10, %9\n\t"                      \
  "sq      %10, " #OFF "(%1)\n\t"

/* 16-byte aligned rows of 128 pixels and more: 128 pixels per load.  The
 * general kernel lost to this on hardware for that shape only.
 */
static void
ft_bitmap_mmi_convert_mono_row_tree( const FT_Byte*  src,
                    FT_Byte*        dst,
                    FT_UInt         width )
{
  FT_UInt  x = 0;


  if ( !( (FT_ULong)src & 15UL ) && !( (FT_ULong)dst & 15UL ) )
  {
    FT_UInt   blocks = width >> 7;       /* 128 pixels per block */
    FT_ULong  s, a, b, v0, v1, v2, m, one, t;
    const FT_Byte*  sp = src;
    FT_Byte*        dp = dst;


    if ( blocks )
    {
      x = blocks << 7;
      __asm__ volatile (
        ".set push\n\t" ".set noreorder\n\t"
        "lq      %8, 0(%12)\n\t"
        "lq      %9, 0(%13)\n\t"
        "1:\n\t"
        "lq      %2, 0(%0)\n\t"
        "pextlb  %3, %2, %2\n\t"
        "pextub  %4, %2, %2\n\t"
        "pextlh  %5, %3, %3\n\t"
        "pextuh  %6, %3, %3\n\t"
        "pextlh  %7, %4, %4\n\t"
        "pextuh  %4, %4, %4\n\t"
        /* %5=A0 %6=A1 %7=B0 %4=B1 ; each expands to two vectors */
        "pextlw  %2, %5, %5\n\t"
        FT_MMI_X_MONO_VEC( %2, 0 )
        "pextuw  %2, %5, %5\n\t"
        FT_MMI_X_MONO_VEC( %2, 16 )
        "pextlw  %2, %6, %6\n\t"
        FT_MMI_X_MONO_VEC( %2, 32 )
        "pextuw  %2, %6, %6\n\t"
        FT_MMI_X_MONO_VEC( %2, 48 )
        "pextlw  %2, %7, %7\n\t"
        FT_MMI_X_MONO_VEC( %2, 64 )
        "pextuw  %2, %7, %7\n\t"
        FT_MMI_X_MONO_VEC( %2, 80 )
        "pextlw  %2, %4, %4\n\t"
        FT_MMI_X_MONO_VEC( %2, 96 )
        "pextuw  %2, %4, %4\n\t"
        FT_MMI_X_MONO_VEC( %2, 112 )
        "addiu   %0, %0, 16\n\t"
        "addiu   %11, %11, -1\n\t"
        "bgtz    %11, 1b\n\t"
        "addiu   %1, %1, 128\n\t"
        ".set pop\n\t"
        : "+r" ( sp ), "+r" ( dp ), "=&r" ( s ), "=&r" ( a ), "=&r" ( b ),
          "=&r" ( v0 ), "=&r" ( v1 ), "=&r" ( v2 ), "=&r" ( m ),
          "=&r" ( one ), "=&r" ( t ), "+r" ( blocks )
        : "r" ( ft_mmi_bitmask16 ), "r" ( ft_mmi_one16 )
        : "memory" );
    }
  }

  if ( x < width )
    ft_mmi_convert_1( src + ( x >> 3 ), dst + x, width - x );
}
#undef FT_MMI_X_MONO_VEC

#endif /* FTBITMAP_CONVERT_MMI_EXT_H_ */
