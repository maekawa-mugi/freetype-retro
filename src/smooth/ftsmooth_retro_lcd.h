/****************************************************************************
 *
 * ftsmooth_retro_lcd.h
 *
 *   Optional exact five-tap LCD span accumulation.
 *
 * This file is part of the FreeType project, and may only be used,
 * modified, and distributed under the terms of the FreeType project
 * license, LICENSE.TXT.
 *
 */

#ifndef FTSMOOTH_RETRO_LCD_H_
#define FTSMOOTH_RETRO_LCD_H_

/* The original direct LCD filter adds five independently truncated
 * coverage*weight contributions to each destination byte.
 * Every write is byte-sized, so the effective arithmetic is modulo 256.
 * Keep that behavior, even when adjacent spans overlap.
 *
 * We calculate the five taps once per span and replace the interior of
 * horizontal spans with a uniform modulo-256 byte increment.
 */
#ifdef FT_CONFIG_OPTION_MMI_LCD_MASK_SPANS

#include <freetype/internal/ftmmi_mask_retro.h>

extern void  ft_mmi_lcd_span( FT_Byte*  dst, FT_UInt  n,
                              unsigned long long  ramp );
extern void  ft_mmi_lcd_v_rows( FT_Byte*  dst, FT_UInt  n,
                                unsigned long long  taps, FT_Int  pitch );

__asm__ (
  ".set push\n"
  ".set noreorder\n"
  ".set noat\n"
  "  .pushsection .text\n"
  /* ----------------------------------------------------------- LCD spans */
  /* A filtered span is the difference of two step functions: S rises from 0
   * to T at the start, E is the same step at the end, and every byte gets
   * +S-E (mod 256).  Shifting the steps into place with QFSRV replaces the
   * scalar head/tail loops and the masks.
   *
   * void ft_mmi_lcd_span( FT_Byte* dst, FT_UInt n, unsigned long long ramp )
   * ramp: first eight step bytes h0 h1 h2 h3 T T T T; n + 4 bytes are
   * touched.  n > 0 */
  "    .p2align 4\n"
  "    .ent    ft_mmi_lcd_span\n"
  "ft_mmi_lcd_span:\n"
  "    mtsab   $4, 15\n"                      /* 15 - (dst & 15) */
  "    addu    $5, $4, $5\n"                  /* end = dst + n */
  "    dsrl32  $8, $6, 0\n"
  "    pextlw  $8, $8, $8\n"
  "    addiu   $7, $5, 3\n"
  "    pcpyld  $8, $8, $8\n"                  /* T x16 */
  "    srl     $7, $7, 4\n"
  "    dsrl    $9, $6, 8\n"
  "    sll     $7, $7, 4\n"                   /* last quad touched */
  "    dsll32  $10, $6, 24\n"                 /* h0 in byte 7 */
  "    srl     $4, $4, 4\n"
  "    dsll32  $11, $8, 24\n"
  "    sll     $4, $4, 4\n"                   /* first quad */
  "    or      $9, $9, $11\n"
  "    pcpyld  $10, $10, $0\n"                /* step >> -15 bytes */
  "    pcpyld  $9, $8, $9\n"                  /* step >> 1 byte */
  "    srl     $6, $5, 4\n"
  "    qfsrv   $12, $9, $10\n"                /* S, first quad */
  "    qfsrv   $13, $8, $9\n"                 /* S, second quad */
  "    sll     $6, $6, 4\n"                   /* quad holding the end step */
  "    lq      $2, 0($4)\n"
  "    nop\n"
  "    mtsab   $5, 15\n"
  "    qfsrv   $14, $9, $10\n"                /* E, first quad */
  "    qfsrv   $15, $8, $9\n"                 /* E, second quad */
  "    beq     $4, $6, 3f\n"
  "     paddb  $2, $2, $12\n"
  "    sq      $2, 0($4)\n"
  "    por     $12, $13, $0\n"
  "    addiu   $4, $4, 16\n"
  "    subu    $5, $6, $4\n"
  "    beqz    $5, 25f\n"
  "     srl    $5, $5, 4\n"
  /* second quad may still carry the ramp */
  "    lq      $2, 0($4)\n"
  "    addiu   $5, $5, -5\n"
  "    paddb   $2, $2, $12\n"
  "    por     $12, $8, $0\n"
  "    sq      $2, 0($4)\n"
  "    bltz    $5, 2f\n"
  "     addiu  $4, $4, 16\n"
  "    .p2align 4\n"
  "1:\n"
  "    lq      $2, 0($4)\n"
  "    lq      $3, 16($4)\n"
  "    paddb   $2, $2, $8\n"
  "    lq      $9, 32($4)\n"
  "    paddb   $3, $3, $8\n"
  "    lq      $10, 48($4)\n"
  "    paddb   $9, $9, $8\n"
  "    sq      $2, 0($4)\n"
  "    paddb   $10, $10, $8\n"
  "    sq      $3, 16($4)\n"
  "    addiu   $5, $5, -4\n"
  "    sq      $9, 32($4)\n"
  "    addiu   $4, $4, 64\n"
  "    bgez    $5, 1b\n"
  "     sq     $10, -16($4)\n"
  "2:\n"
  "    addiu   $5, $5, 4\n"
  "    beqz    $5, 25f\n"
  "     nop\n"
  "21:\n"
  "    lq      $2, 0($4)\n"
  "    addiu   $5, $5, -1\n"
  "    paddb   $2, $2, $8\n"
  "    addiu   $4, $4, 16\n"
  "    nop\n"                                 /* R5900 short-loop bug: 7 or more */
  "    bnez    $5, 21b\n"
  "     sq     $2, -16($4)\n"
  "25:\n"
  "    lq      $2, 0($4)\n"                   /* $4 = end quad */
  "    por     $13, $8, $0\n"
  "    paddb   $2, $2, $12\n"
  "3:\n"
  "    psubb   $2, $2, $14\n"
  "    beq     $4, $7, 8f\n"
  "     sq     $2, 0($4)\n"
  "    lq      $2, 16($4)\n"
  "    paddb   $2, $2, $13\n"
  "    psubb   $2, $2, $15\n"
  "    jr      $31\n"
  "     sq     $2, 16($4)\n"
  "8:\n"
  "    jr      $31\n"
  "     nop\n"
  "    .end    ft_mmi_lcd_span\n"

  /* void ft_mmi_lcd_v_rows( FT_Byte* dst, FT_UInt n, unsigned long long taps,
   *                      FT_Int pitch )
   * Adds byte k of taps (mod 256) to n bytes of row k, ft_mmi_k = 0..4.  n > 0 */
  "    .p2align 4\n"
  "    .ent    ft_mmi_lcd_v_rows\n"
  "ft_mmi_lcd_v_rows:\n"
  "    lui     $9, %hi(ft_mmi_head_mask)\n"
  "    addiu   $5, $5, -1\n"
  "    addiu   $9, $9, %lo(ft_mmi_head_mask)\n"
  "    addiu   $11, $0, 5\n"
  "1:\n"
  "    andi    $1, $6, 255\n"
  "    dsrl    $6, $6, 8\n"
  "    beqz    $1, 8f\n"
  "     sll    $2, $1, 8\n"
  "    or      $1, $1, $2\n"
  "    andi    $3, $4, 15\n"
  "    pcpyh   $2, $1\n"
  "    subu    $10, $4, $3\n"                 /* first quad */
  "    addu    $8, $4, $5\n"
  "    sll     $3, $3, 4\n"
  "    pcpyld  $2, $2, $2\n"                  /* tap x16 */
  "    addu    $3, $3, $9\n"
  "    andi    $1, $8, 15\n"
  "    lq      $24, 0($3)\n"
  "    subu    $8, $8, $1\n"                  /* last quad */
  "    sll     $1, $1, 4\n"
  "    addu    $1, $1, $9\n"
  "    lq      $25, 16($1)\n"
  "    pand    $24, $24, $2\n"
  "    lq      $3, 0($10)\n"
  "    bne     $10, $8, 2f\n"
  "     pnor   $25, $25, $0\n"
  "    pand    $24, $24, $25\n"
  "    paddb   $3, $3, $24\n"
  "    b       8f\n"
  "     sq     $3, 0($10)\n"
  "2:\n"
  "    paddb   $3, $3, $24\n"
  "    subu    $12, $8, $10\n"
  "    srl     $12, $12, 4\n"
  "    sq      $3, 0($10)\n"
  "    addiu   $12, $12, -5\n"                /* interior quads - 4 */
  "    bltz    $12, 4f\n"
  "     addiu  $10, $10, 16\n"
  "    .p2align 4\n"
  "3:\n"
  "    lq      $3, 0($10)\n"
  "    lq      $13, 16($10)\n"
  "    paddb   $3, $3, $2\n"
  "    lq      $14, 32($10)\n"
  "    paddb   $13, $13, $2\n"
  "    lq      $15, 48($10)\n"
  "    paddb   $14, $14, $2\n"
  "    sq      $3, 0($10)\n"
  "    paddb   $15, $15, $2\n"
  "    sq      $13, 16($10)\n"
  "    addiu   $12, $12, -4\n"
  "    sq      $14, 32($10)\n"
  "    addiu   $10, $10, 64\n"
  "    bgez    $12, 3b\n"
  "     sq     $15, -16($10)\n"
  "4:\n"
  "    addiu   $12, $12, 4\n"
  "    beqz    $12, 6f\n"
  "     nop\n"
  "5:\n"
  "    lq      $3, 0($10)\n"
  "    addiu   $12, $12, -1\n"
  "    paddb   $3, $3, $2\n"
  "    addiu   $10, $10, 16\n"
  "    nop\n"
  "    bnez    $12, 5b\n"
  "     sq     $3, -16($10)\n"
  "6:\n"
  "    lq      $3, 0($10)\n"
  "    pand    $25, $25, $2\n"
  "    paddb   $3, $3, $25\n"
  "    sq      $3, 0($10)\n"
  "8:\n"
  "    addiu   $11, $11, -1\n"
  "    bnez    $11, 1b\n"
  "     addu   $4, $4, $7\n"
  "    jr      $31\n"
  "     nop\n"
  "    .end    ft_mmi_lcd_v_rows\n"
  "  .popsection\n"
  ".set pop\n" );

/* dst is the first destination touched, i.e. two bytes to the
 * left of the first source sample, as in the original smooth renderer.
 */
static void
ft_smooth_retro_lcd_horizontal( unsigned char*        dst,
                                FT_UInt               len,
                                FT_Byte               coverage,
                                const unsigned char*  weight )
{
  FT_UInt  h0, h1, h2, h3, t;


  if ( !len )
    return;

  h0 =        ( (FT_UInt)coverage * weight[0] + 85U ) >> 8;
  h1 = h0 + ( ( (FT_UInt)coverage * weight[1] + 85U ) >> 8 );
  h2 = h1 + ( ( (FT_UInt)coverage * weight[2] + 85U ) >> 8 );
  h3 = h2 + ( ( (FT_UInt)coverage * weight[3] + 85U ) >> 8 );
  t  = h3 + ( ( (FT_UInt)coverage * weight[4] + 85U ) >> 8 );

  t  = ( t & 255U ) * 0x01010101U;
  h0 = ( h0 & 255U )           | ( ( h1 & 255U ) << 8 ) |
       ( ( h2 & 255U ) << 16 ) | ( h3 << 24 );

  ft_mmi_lcd_span( dst, len, ( (unsigned long long)t << 32 ) | h0 );
}


/* Each vertical tap writes a separate bitmap row; both positive and
 * negative pitch are supported.
 */
static void
ft_smooth_retro_lcd_vertical( unsigned char*        dst,
                              FT_UInt               len,
                              FT_Byte               coverage,
                              const unsigned char*  weight,
                              FT_Int                pitch )
{
  FT_UInt  lo = 0, hi, k;


  if ( !len )
    return;

  for ( k = 0; k < 4; ++k )
    lo |= ( ( ( (FT_UInt)coverage * weight[k] + 85U ) >> 8 ) & 255U ) <<
          ( 8 * k );
  hi = ( ( (FT_UInt)coverage * weight[4] + 85U ) >> 8 ) & 255U;

  ft_mmi_lcd_v_rows( dst, len, ( (unsigned long long)hi << 32 ) | lo,
                     pitch );
}

#else /* !FT_CONFIG_OPTION_MMI_LCD_MASK_SPANS */

static void
ft_smooth_retro_lcd_add_bytes( unsigned char*  p,
                               FT_UInt         len,
                               FT_UInt         increment )
{
  FT_Byte  delta = (FT_Byte)increment;
  FT_UInt  i = 0;


  if ( !delta || !len )
    return;

  for ( ; i < len; i++ )
    p[i] = (FT_Byte)( p[i] + delta );
}



/* dst is the first destination touched, i.e. two bytes to the
 * left of the first source sample, as in the original smooth renderer.
 * The renderer itself guarantees the four-filter-sample border.
 */
static void
ft_smooth_retro_lcd_horizontal( unsigned char*        dst,
                                FT_UInt               len,
                                FT_Byte               coverage,
                                const unsigned char*  weight )
{
  FT_UInt  tap[5];
  FT_UInt  i, k, total = 0;


  if ( !len )
    return;

  for ( k = 0; k < 5; k++ )
  {
    tap[k] = ( (FT_UInt)coverage * weight[k] + 85U ) >> 8;
    total += tap[k];
  }

  if ( len < 5 )
  {
    /* The head/tail regions overlap; use the exact original order. */
    for ( i = 0; i < len; ++i )
      for ( k = 0; k < 5; ++k )
        dst[i + k] = (FT_Byte)( dst[i + k] + tap[k] );
  }
  else
  {
    FT_UInt  head = 0;


    /* First four output pixels receive progressively more taps. */
    for ( i = 0; i < 4; ++i )
    {
      head += tap[i];
      dst[i] = (FT_Byte)( dst[i] + head );
    }

    /* All five taps reach each interior destination pixel. */
    ft_smooth_retro_lcd_add_bytes( dst + 4, len - 4, total );

    /* Four tail pixels receive progressively fewer taps. */
    for ( i = 0; i < 4; ++i )
    {
      FT_UInt  tail = 0;


      for ( k = i + 1; k < 5; ++k )
        tail += tap[k];

      dst[len + i] = (FT_Byte)( dst[len + i] + tail );
    }
  }
}


/* Each vertical tap writes a separate bitmap row, so a 2-D stencil
 * becomes five constant-increment spans.  No rounded intermediates
 * are combined, and both positive and negative pitch are supported.
 */
static void
ft_smooth_retro_lcd_vertical( unsigned char*        dst,
                              FT_UInt               len,
                              FT_Byte               coverage,
                              const unsigned char*  weight,
                              FT_Int                pitch )
{
  FT_UInt  k;


  if ( !len )
    return;

  for ( k = 0; k < 5; ++k )
  {
    FT_UInt  increment =
      ( (FT_UInt)coverage * weight[k] + 85U ) >> 8;


    ft_smooth_retro_lcd_add_bytes( dst, len, increment );

    /* Do not form an unused pointer one row beyond the final tap,
     * particularly when pitch is negative and dst is the last row.
     */
    if ( k < 4 )
      dst += pitch;
  }
}

#endif /* !FT_CONFIG_OPTION_MMI_LCD_MASK_SPANS */

#endif /* FTSMOOTH_RETRO_LCD_H_ */
