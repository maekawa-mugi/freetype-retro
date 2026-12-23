/****************************************************************************
 *
 * ftbitmap_bgra_gray_mmi.h
 *
 *   Optional PS2 R5900 MMI BGRA to GRAY row conversion.
 *   Included internally by ftbitmap.c, not a public API.
 *
 * This file is part of the FreeType project, and may only be used,
 * modified, and distributed under the terms of the FreeType project
 * license, LICENSE.TXT.
 *
 */

#ifndef FTBITMAP_BGRA_GRAY_MMI_H_
#define FTBITMAP_BGRA_GRAY_MMI_H_

#if !defined( __mips__ ) || !defined( __GNUC__ )
#error "FT_CONFIG_OPTION_MMI_BGRA_GRAY requires R5900/GCC MMI support"
#endif

/*
 * The scalar conversion is
 *
 *   l = ( 4731*B*B + 46868*G*G + 13937*R*R ) >> 16;
 *   output = A ? A - l / A : 0;
 *
 * Four pixels at a time, B*B, G*G and R*R come from two PMULTH.  With
 * y = x*x - 32768 and the green weight reduced by 65536 the three weights
 * sum to zero, so
 *
 *   l = ( ( 4731*yb - 18668*yg + 13937*yr ) >>a 16 ) + g*g
 *
 * exactly, and every operand fits a signed halfword for PMULTH/PMADDH.
 * The division by A uses a reciprocal that is exact for 0 <= l <= 65025.
 * No lookup tables are built per call.
 */

/* One pixel, exact: squares by multiplication, reciprocal division. */
static void
ft_bitmap_mmi_bgra_gray_tail( FT_Byte*        dst,
                              const FT_Byte*  src,
                              FT_UInt         width )
{
  FT_UInt  i;


  for ( i = 0; i < width; i++, src += 4 )
  {
    FT_UInt  a = src[3];


    if ( !a )
      dst[i] = 0;
    else
    {
      FT_UInt32  b = src[0], g = src[1], r = src[2];
      FT_UInt32  l = ( 4731U * ( b * b ) + 46868U * ( g * g ) +
                       13937U * ( r * r ) ) >> 16;


      dst[i] = (FT_Byte)( a - ft_bitmap_retro_gray_divide( l, a ) );
    }
  }
}

/* m[a]=ceil(2^31/a), m[0]=0: floor(l/a)==hi32((2*l)*m[a]) for 0<=l<=65025 */
static const FT_UInt32 ft_bgra_gray_m31[256] __attribute__((aligned(64))) = {
  0U, 2147483648U, 1073741824U, 715827883U, 536870912U, 429496730U, 357913942U, 306783379U,
  268435456U, 238609295U, 214748365U, 195225787U, 178956971U, 165191050U, 153391690U, 143165577U,
  134217728U, 126322568U, 119304648U, 113025456U, 107374183U, 102261127U, 97612894U, 93368855U,
  89478486U, 85899346U, 82595525U, 79536432U, 76695845U, 74051161U, 71582789U, 69273667U,
  67108864U, 65075263U, 63161284U, 61356676U, 59652324U, 58040099U, 56512728U, 55063684U,
  53687092U, 52377650U, 51130564U, 49941481U, 48806447U, 47721859U, 46684428U, 45691142U,
  44739243U, 43826197U, 42949673U, 42107523U, 41297763U, 40518560U, 39768216U, 39045158U,
  38347923U, 37675152U, 37025581U, 36398028U, 35791395U, 35204650U, 34636834U, 34087043U,
  33554432U, 33038210U, 32537632U, 32051995U, 31580642U, 31122952U, 30678338U, 30246249U,
  29826162U, 29417585U, 29020050U, 28633116U, 28256364U, 27889399U, 27531842U, 27183338U,
  26843546U, 26512144U, 26188825U, 25873297U, 25565282U, 25264514U, 24970741U, 24683721U,
  24403224U, 24129030U, 23860930U, 23598722U, 23342214U, 23091223U, 22845571U, 22605092U,
  22369622U, 22139007U, 21913099U, 21691755U, 21474837U, 21262215U, 21053762U, 20849356U,
  20648882U, 20452226U, 20259280U, 20069941U, 19884108U, 19701685U, 19522579U, 19346700U,
  19173962U, 19004281U, 18837576U, 18673771U, 18512791U, 18354562U, 18199014U, 18046082U,
  17895698U, 17747799U, 17602325U, 17459217U, 17318417U, 17179870U, 17043522U, 16909321U,
  16777216U, 16647161U, 16519105U, 16393005U, 16268816U, 16146494U, 16025998U, 15907287U,
  15790321U, 15675064U, 15561476U, 15449523U, 15339169U, 15230381U, 15123125U, 15017369U,
  14913081U, 14810233U, 14708793U, 14608733U, 14510025U, 14412642U, 14316558U, 14221747U,
  14128182U, 14035841U, 13944700U, 13854734U, 13765921U, 13678240U, 13591669U, 13506187U,
  13421773U, 13338408U, 13256072U, 13174747U, 13094413U, 13015053U, 12936649U, 12859184U,
  12782641U, 12707004U, 12632257U, 12558384U, 12485371U, 12413201U, 12341861U, 12271336U,
  12201612U, 12132676U, 12064515U, 11997116U, 11930465U, 11864551U, 11799361U, 11734884U,
  11671107U, 11608020U, 11545612U, 11483870U, 11422786U, 11362348U, 11302546U, 11243370U,
  11184811U, 11126859U, 11069504U, 11012737U, 10956550U, 10900933U, 10845878U, 10791376U,
  10737419U, 10683999U, 10631108U, 10578738U, 10526881U, 10475530U, 10424678U, 10374318U,
  10324441U, 10275042U, 10226113U, 10177648U, 10129640U, 10082083U, 10034971U, 9988297U,
  9942054U, 9896239U, 9850843U, 9805862U, 9761290U, 9717121U, 9673350U, 9629972U,
  9586981U, 9544372U, 9502141U, 9460281U, 9418788U, 9377658U, 9336886U, 9296467U,
  9256396U, 9216669U, 9177281U, 9138229U, 9099507U, 9061113U, 9023041U, 8985288U,
  8947849U, 8910721U, 8873900U, 8837382U, 8801163U, 8765240U, 8729609U, 8694266U,
  8659209U, 8624433U, 8589935U, 8555712U, 8521761U, 8488078U, 8454661U, 8421505U,
};

extern void  ft_mmi_bgra_gray_row( FT_Byte*  dst, const FT_Byte*  src,
                                   FT_UInt  n, const FT_UInt32*  m31 );

__asm__ (
  ".set push\n"
  ".set noreorder\n"
  ".set noat\n"
  "  .pushsection .rodata\n"
  "    .p2align 6\n"
  "ft_mmi_bgra_const:\n"
  "    .rept 4\n"
  "    .word 0x00ff00ff\n"
  "    .endr\n"
  "    .rept 4\n"
  "    .word 0x80008000\n"
  "    .endr\n"
  "    .rept 4\n"
  "    .half 4731, 13937\n"                   /* B, R */
  "    .endr\n"
  "    .rept 4\n"
  "    .half -18668, 0\n"                     /* G (46868 - 65536), A ignored */
  "    .endr\n"
  "    .rept 4\n"
  "    .word 1\n"
  "    .endr\n"
  "  .popsection\n"

  "  .pushsection .text\n"
  /* -------------------------------------------------------- BGRA -> GRAY */
  /* void ft_mmi_bgra_gray_row( FT_Byte* dst, const FT_Byte* src, FT_UInt n,
   *                         const FT_UInt32* m31 )              n >= 4
   * Any alignment.  l = (4731 B^2 + 46868 G^2 + 13937 R^2) >> 16 with two
   * multiplies fewer than master; l / A by PMULTUW; quads that are entirely
   * transparent or opaque skip the division.  A remainder is handled by one
   * overlapping last quad. */
  "    .p2align 4\n"
  "    .ent    ft_mmi_bgra_gray_row\n"
  "ft_mmi_bgra_gray_row:\n"
  "    lui     $2, %hi(ft_mmi_bgra_const)\n"
  "    addiu   $2, $2, %lo(ft_mmi_bgra_const)\n"
  "    lq      $8, 0($2)\n"
  "    lq      $9, 16($2)\n"
  "    lq      $10, 32($2)\n"
  "    lq      $11, 48($2)\n"
  "    lq      $15, 64($2)\n"
  "    addiu   $25, $0, -1\n"
  "    dsrl32  $25, $25, 0\n"                 /* four opaque alphas */
  "    addiu   $6, $6, -4\n"
  "    .p2align 4\n"
  "1:\n"
  "    ldr     $2, 0($5)\n"
  "    ldl     $2, 7($5)\n"
  "    ldr     $3, 8($5)\n"
  "    ldl     $3, 15($5)\n"
  "    pcpyld  $2, $3, $2\n"
  "    psrlw   $14, $2, 24\n"                 /* A */
  "    ppach   $3, $0, $14\n"
  "    ppacb   $3, $0, $3\n"
  "    beqz    $3, 4f\n"
  "     pand   $12, $2, $8\n"                 /* B, R */
  "    psrlw   $13, $2, 8\n"
  "    pmulth  $0, $12, $12\n"
  "    pand    $13, $13, $8\n"                /* G, A */
  "    pmfhl.lh $12\n"                        /* B*B, R*R */
  "    pmulth  $13, $13, $13\n"               /* G*G as words */
  "    pxor    $12, $12, $9\n"
  "    phmadh  $12, $12, $10\n"
  "    pxor    $24, $13, $9\n"
  "    pmulth  $24, $24, $11\n"
  "    paddw   $12, $12, $24\n"
  "    psraw   $12, $12, 16\n"
  "    bne     $3, $25, 3f\n"
  "     paddw  $12, $12, $13\n"               /* l */
  /* opaque: 255 - l / 255 */
  "    psrlw   $13, $12, 8\n"
  "    paddw   $12, $12, $15\n"
  "    paddw   $12, $12, $13\n"
  "    psrlw   $12, $12, 8\n"
  "    pnor    $12, $12, $0\n"
  "    b       4f\n"
  "     ppach  $3, $0, $12\n"
  "3:\n"
  /* floor( l / A ) = high word of (2 l) * ceil( 2^31 / A ) */
  "    lbu     $1, 3($5)\n"
  "    lbu     $2, 7($5)\n"
  "    sll     $1, $1, 2\n"
  "    addu    $1, $1, $7\n"
  "    sll     $2, $2, 2\n"
  "    lw      $24, 0($1)\n"
  "    addu    $2, $2, $7\n"
  "    lbu     $1, 11($5)\n"
  "    paddw   $12, $12, $12\n"
  "    lw      $2, 0($2)\n"
  "    pextlw  $13, $0, $12\n"
  "    sll     $1, $1, 2\n"
  "    pcpyld  $24, $2, $24\n"
  "    addu    $1, $1, $7\n"
  "    pmultuw $0, $13, $24\n"
  "    lbu     $2, 15($5)\n"
  "    pextuw  $12, $0, $12\n"
  "    lw      $3, 0($1)\n"
  "    sll     $2, $2, 2\n"
  "    addu    $2, $2, $7\n"
  "    lw      $2, 0($2)\n"
  "    pmfhi   $13\n"
  "    pcpyld  $3, $2, $3\n"
  "    pmultuw $0, $12, $3\n"
  "    pmfhi   $12\n"
  "    ppacw   $12, $12, $13\n"
  "    psubw   $12, $14, $12\n"
  "    ppach   $3, $0, $12\n"
  "4:\n"
  /* reached with bytes in $3 (transparent) or halfwords in $3 */
  "    ppacb   $3, $0, $3\n"
  "    addiu   $5, $5, 16\n"
  "    swr     $3, 0($4)\n"
  "    addiu   $6, $6, -4\n"
  "    swl     $3, 3($4)\n"
  "    bgez    $6, 1b\n"
  "     addiu  $4, $4, 4\n"
  "    addiu   $6, $6, 4\n"
  "    blez    $6, 9f\n"
  "     addiu  $1, $6, -4\n"                  /* step back so the last quad ends at n */
  "    addu    $4, $4, $1\n"
  "    sll     $1, $1, 2\n"
  "    addu    $5, $5, $1\n"
  "    b       1b\n"
  "     por    $6, $0, $0\n"
  "9:\n"
  "    jr      $31\n"
  "     nop\n"
  "    .end    ft_mmi_bgra_gray_row\n"
  "  .popsection\n"
  ".set pop\n" );

static void
ft_bitmap_mmi_bgra_gray_row( FT_Byte*        dst,
                             const FT_Byte*  src,
                             FT_UInt         width )
{
  if ( width >= 4 )
    ft_mmi_bgra_gray_row( dst, src, width, ft_bgra_gray_m31 );
  else
    ft_bitmap_mmi_bgra_gray_tail( dst, src, width );
}

#endif /* FTBITMAP_BGRA_GRAY_MMI_H_ */
