//
//  FILE:  softshader.h
//  DESC:  Software shader interface and built-in shaders.
//         A shader is a function called per-pixel during
//         scanline rasterization.
//

#pragma once

#include <softwareRender/renderdefs.h>
#include <emmintrin.h>
#include <algorithm>

//
//  Built-in shaders
//
namespace NShader
{
    // Texture: RGB; alpha is ignored.
    // Copies the texel's color directly to the screen with no tinting,
    // blending, or filtering effects.
    inline bool textDefault( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        *pDBuffer = texel;
        return true;
    }

    // Texture: RGB; alpha is ignored.
    // Tints the texel by multiplying each RGB channel with the matching color
    // channel. This is the simple version: it always multiplies, truncates the
    // result, ignores the uniform alpha, and always writes opaque alpha 255.
    inline bool textColorMod( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        uint32_t r = ((texel >> 16) & 0xFF) * color.r / 255;
        uint32_t g = ((texel >>  8) & 0xFF) * color.g / 255;
        uint32_t b = ( texel        & 0xFF) * color.b / 255;
        *pDBuffer = (255u << 24) | (r << 16) | (g << 8) | b;
        return true;
    }

    // Texture: RGBA with hard alpha; alpha 255 is opaque, any lower alpha is
    // discarded.
    // Applies the same RGB tint as textColorMod, but skips any texel whose
    // alpha is not exactly 255 instead of drawing it. Written pixels are
    // opaque, and the uniform color's alpha is ignored.
    inline bool textColorModAlphaTest( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        if( ((texel >> 24) & 0xFF) != 255 )
            return false;

        uint32_t r = ((texel >> 16) & 0xFF) * color.r / 255;
        uint32_t g = ((texel >>  8) & 0xFF) * color.g / 255;
        uint32_t b = ( texel        & 0xFF) * color.b / 255;
        *pDBuffer = (255u << 24) | (r << 16) | (g << 8) | b;
        return true;
    }

    // Texture: RGBA with hard alpha; alpha 255 is opaque, any lower alpha is
    // discarded.
    // Keeps fully opaque pixels and drops any pixel with partial or zero
    // transparency, leaving the screen untouched where pixels are dropped.
    inline bool textAlphaTest( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        if( ((texel >> 24) & 0xFF) != 255 )
            return false;

        *pDBuffer = texel;
        return true;
    }

    // Texture: RGB; alpha is ignored when tinting.
    // Same tint as textColorMod, but with two differences: when the uniform
    // color is pure white (r, g, b, and a all 255) it copies the texel
    // unchanged, including alpha; otherwise it multiplies with rounded results
    // and writes opaque alpha 255. The uniform alpha only affects whether the
    // pure-white fast path is used; it does not fade the tint.
    inline bool textColorModulation( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        if( color.r != 255 || color.g != 255 || color.b != 255 || color.a != 255 )
        {
            // (product + 1 + (product >> 8)) >> 8 approximates product / 255
            uint32_t pr = ((texel >> 16) & 0xFF) * color.r;
            uint32_t pg = ((texel >>  8) & 0xFF) * color.g;
            uint32_t pb = ( texel        & 0xFF) * color.b;
            uint32_t r = (pr + 1 + (pr >> 8)) >> 8;
            uint32_t g = (pg + 1 + (pg >> 8)) >> 8;
            uint32_t b = (pb + 1 + (pb >> 8)) >> 8;
            *pDBuffer = (255u << 24) | (r << 16) | (g << 8) | b;
        }
        else
        {
            *pDBuffer = texel;
        }

        return true;
    }

    // Texture: RGB; alpha is ignored.
    // Converts each texel's color to a weighted grayscale value, writes it
    // opaque, and ignores the uniform color.
    inline bool textGrayscale( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        uint32_t r = (texel >> 16) & 0xFF;
        uint32_t g = (texel >>  8) & 0xFF;
        uint32_t b =  texel        & 0xFF;
        uint32_t gray = (r * 77 + g * 150 + b * 29) >> 8;
        *pDBuffer = (255u << 24) | (gray << 16) | (gray << 8) | gray;
        return true;
    }

    // Texture: RGBA with straight alpha; alpha controls blending.
    // Blends the texel over the existing screen color using the texel's own
    // alpha as opacity. Fully transparent pixels are skipped, fully opaque
    // pixels replace the screen color, and partial alpha blends the two. The
    // written result is opaque, and the uniform color is ignored.
    inline bool textAlphaBlend( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        uint32_t srcA = (texel >> 24) & 0xFF;

        // Fully transparent — skip
        if( srcA == 0 )
            return false;

        // Fully opaque — no blending needed
        if( srcA == 255 )
        {
            *pDBuffer = texel;
            return true;
        }

        // Blend: out = src * srcA/255 + dst * (255 - srcA)/255
        uint32_t invA = 255 - srcA;
        uint32_t dstColor = *pDBuffer;

        uint32_t pr = ((texel >> 16) & 0xFF) * srcA + ((dstColor >> 16) & 0xFF) * invA;
        uint32_t pg = ((texel >>  8) & 0xFF) * srcA + ((dstColor >>  8) & 0xFF) * invA;
        uint32_t pb = ( texel        & 0xFF) * srcA + ( dstColor        & 0xFF) * invA;

        uint32_t r = (pr + 1 + (pr >> 8)) >> 8;
        uint32_t g = (pg + 1 + (pg >> 8)) >> 8;
        uint32_t b = (pb + 1 + (pb >> 8)) >> 8;

        *pDBuffer = (255u << 24) | (r << 16) | (g << 8) | b;
        return true;
    }

    // Texture: RGB; alpha is ignored (opacity comes from the uniform color).
    // Tints the texel by the uniform color's RGB, then blends it onto the
    // screen using the uniform color's alpha as opacity. Zero alpha skips the
    // pixel, 255 replaces the screen color, and values in between blend.
    inline bool textColorAlphaBlend( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        if( color.a == 0 )
            return false;

        // Color modulate the texel
        uint32_t mr = ((texel >> 16) & 0xFF) * color.r;
        uint32_t mg = ((texel >>  8) & 0xFF) * color.g;
        uint32_t mb = ( texel        & 0xFF) * color.b;
        uint32_t srcR = (mr + 1 + (mr >> 8)) >> 8;
        uint32_t srcG = (mg + 1 + (mg >> 8)) >> 8;
        uint32_t srcB = (mb + 1 + (mb >> 8)) >> 8;

        if( color.a == 255 )
        {
            *pDBuffer = (255u << 24) | (srcR << 16) | (srcG << 8) | srcB;
            return true;
        }

        // Blend modulated texel with destination
        uint32_t invA = 255 - color.a;
        uint32_t dstColor = *pDBuffer;

        uint32_t pr = srcR * color.a + ((dstColor >> 16) & 0xFF) * invA;
        uint32_t pg = srcG * color.a + ((dstColor >>  8) & 0xFF) * invA;
        uint32_t pb = srcB * color.a + ( dstColor        & 0xFF) * invA;

        uint32_t r = (pr + 1 + (pr >> 8)) >> 8;
        uint32_t g = (pg + 1 + (pg >> 8)) >> 8;
        uint32_t b = (pb + 1 + (pb >> 8)) >> 8;

        *pDBuffer = (255u << 24) | (r << 16) | (g << 8) | b;
        return true;
    }

    // (p + 1 + (p >> 8)) >> 8 approximates p / 255 in each 16-bit lane
    inline __m128i div255Epi16( __m128i p )
    {
        return _mm_srli_epi16( _mm_add_epi16( _mm_add_epi16( p, _mm_set1_epi16(1) ), _mm_srli_epi16( p, 8 ) ), 8 );
    }

    // Texture: RGBA GUI art with straight alpha; alpha is used as a mask and
    // faded by the uniform color.
    // Tints the texel by the uniform color and combines the texel's alpha with
    // the uniform color's alpha for the final opacity. Fully transparent
    // pixels are skipped, fully opaque pixels replace the screen color, and
    // partial alpha blends over the existing color. Brightened tint colors are
    // clamped, which allows highlighting selected GUI elements.
    inline bool textTintAlphaBlend( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        bool written(false);

        const uint32_t pa = (texel >> 24) * color.a;
        const uint32_t alpha = (pa + 1 + (pa >> 8)) >> 8;

        if( alpha != 0 )
        {
            const __m128i zero = _mm_setzero_si128();

            // Lanes are in memory order: b, g, r, a. The tint is 8.8 fixed point (c + c/128 maps 255 to 256)
            // and may exceed 1.0 (brightened select colors), so multiply with mulhi and clamp to 255
            const __m128i tint = _mm_set_epi16( 0, 0, 0, 0, 256,
                (short)(color.r + (color.r >> 7)), (short)(color.g + (color.g >> 7)), (short)(color.b + (color.b >> 7)) );
            __m128i src = _mm_min_epi16( _mm_mulhi_epu16(
                _mm_slli_epi16( _mm_unpacklo_epi8( _mm_cvtsi32_si128( (int)texel ), zero ), 8 ), tint ), _mm_set1_epi16( 255 ) );

            if( alpha != 255 )
            {
                const __m128i dst = _mm_unpacklo_epi8( _mm_cvtsi32_si128( (int)*pDBuffer ), zero );
                src = div255Epi16( _mm_add_epi16(
                    _mm_mullo_epi16( src, _mm_set1_epi16( (short)alpha ) ),
                    _mm_mullo_epi16( dst, _mm_set1_epi16( (short)(255 - alpha) ) ) ) );
            }

            *pDBuffer = (uint32_t)_mm_cvtsi128_si32( _mm_packus_epi16( src, zero ) ) | 0xFF000000;
            written = true;
        }

        return written;
    }

    // Texture: RGBA GUI art with straight alpha; alpha is used and filtered,
    // for scaled or rotated sprites; sampling clamps at the texture edges.
    // Smoothly samples the surrounding four texels so scaled or rotated GUI
    // art stays smooth instead of blocky, then applies the same tint and alpha
    // fade as textTintAlphaBlend. Transparent texels do not add dark or
    // colored fringes.
    inline bool textTintAlphaBlendBilinear( const uint32_t * pText, uint32_t textureW, uint32_t textureH, int64_t fixU, int64_t fixV, uint32_t * pDBuffer, const CColor<uint32_t> & color )
    {
        bool written(false);

        // Top left texel and 8-bit fractions toward the next texel
        const int64_t u = fixU - (1LL << 31);
        const int64_t v = fixV - (1LL << 31);
        const int x = (int)(u >> 32);
        const int y = (int)(v >> 32);
        const int fu = (int)((u >> 24) & 0xFF);
        const int fv = (int)((v >> 24) & 0xFF);

        const int maxX = (int)textureW - 1;
        const int maxY = (int)textureH - 1;
        const int x0 = std::clamp( x, 0, maxX );
        const int x1 = std::clamp( x + 1, 0, maxX );
        const uint32_t * pRow0 = pText + (std::clamp( y, 0, maxY ) * textureW);
        const uint32_t * pRow1 = pText + (std::clamp( y + 1, 0, maxY ) * textureW);

        const __m128i zero = _mm_setzero_si128();
        const __m128i alphaLanes = _mm_set_epi16( -1, 0, 0, 0, -1, 0, 0, 0 );

        // Each row's two texels in 16-bit lanes (b, g, r, a, b, g, r, a), premultiplied: rgb * a / 255
        __m128i row0 = _mm_unpacklo_epi8( _mm_set_epi32( 0, 0, (int)pRow0[x1], (int)pRow0[x0] ), zero );
        __m128i row1 = _mm_unpacklo_epi8( _mm_set_epi32( 0, 0, (int)pRow1[x1], (int)pRow1[x0] ), zero );
        __m128i a0 = _mm_shufflehi_epi16( _mm_shufflelo_epi16( row0, 0xFF ), 0xFF );
        __m128i a1 = _mm_shufflehi_epi16( _mm_shufflelo_epi16( row1, 0xFF ), 0xFF );
        a0 = _mm_or_si128( _mm_andnot_si128( alphaLanes, a0 ), _mm_and_si128( alphaLanes, _mm_set1_epi16( 255 ) ) );
        a1 = _mm_or_si128( _mm_andnot_si128( alphaLanes, a1 ), _mm_and_si128( alphaLanes, _mm_set1_epi16( 255 ) ) );
        row0 = div255Epi16( _mm_mullo_epi16( row0, a0 ) );
        row1 = div255Epi16( _mm_mullo_epi16( row1, a1 ) );

        // Horizontal lerp (weights sum to 256), then vertical, rounding each
        const __m128i round = _mm_set1_epi16( 128 );
        const __m128i wx = _mm_set_epi16( (short)fu, (short)fu, (short)fu, (short)fu,
            (short)(256 - fu), (short)(256 - fu), (short)(256 - fu), (short)(256 - fu) );
        row0 = _mm_mullo_epi16( row0, wx );
        row1 = _mm_mullo_epi16( row1, wx );
        const __m128i top = _mm_srli_epi16( _mm_add_epi16( _mm_add_epi16( row0, _mm_srli_si128( row0, 8 ) ), round ), 8 );
        const __m128i bot = _mm_srli_epi16( _mm_add_epi16( _mm_add_epi16( row1, _mm_srli_si128( row1, 8 ) ), round ), 8 );
        const __m128i texel = _mm_srli_epi16( _mm_add_epi16( _mm_add_epi16(
            _mm_mullo_epi16( top, _mm_set1_epi16( (short)(256 - fv) ) ),
            _mm_mullo_epi16( bot, _mm_set1_epi16( (short)fv ) ) ), round ), 8 );

        // Filtered alpha times the fade
        const uint32_t texA = (uint32_t)_mm_extract_epi16( texel, 3 );
        const uint32_t pa = texA * color.a;
        const uint32_t alpha = (pa + 1 + (pa >> 8)) >> 8;

        if( alpha != 0 )
        {
            // Tint as in textTintAlphaBlend (8.8, may exceed 1.0). Premultiplied color clamps
            // to the texel's alpha, which matches clamping the straight color to 255
            const __m128i tint = _mm_set_epi16( 0, 0, 0, 0, 256,
                (short)(color.r + (color.r >> 7)), (short)(color.g + (color.g >> 7)), (short)(color.b + (color.b >> 7)) );
            __m128i src = _mm_min_epi16( _mm_mulhi_epu16( _mm_slli_epi16( texel, 8 ), tint ),
                _mm_shufflelo_epi16( texel, 0xFF ) );

            if( alpha != 255 )
            {
                // out = src * fade + dst * (1 - alpha)
                const __m128i dst = _mm_unpacklo_epi8( _mm_cvtsi32_si128( (int)*pDBuffer ), zero );
                src = div255Epi16( _mm_add_epi16(
                    _mm_mullo_epi16( src, _mm_set1_epi16( (short)color.a ) ),
                    _mm_mullo_epi16( dst, _mm_set1_epi16( (short)(255 - alpha) ) ) ) );
            }

            *pDBuffer = (uint32_t)_mm_cvtsi128_si32( _mm_packus_epi16( src, zero ) ) | 0xFF000000;
            written = true;
        }

        return written;
    }

    // Texture: none; texel data and alpha are ignored (use a 1x1 white texture).
    // Draws a solid color box using the uniform color's RGB. The color's alpha
    // is ignored (never blends), the result is always opaque, and RGB channels
    // brighter than 255 are clamped.
    inline bool solidNoAlphaTest( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        *pDBuffer = 0xFF000000 |
            ((std::min)( color.r, 255u ) << 16) |
            ((std::min)( color.g, 255u ) << 8) |
            (std::min)( color.b, 255u );
        return true;
    }

    // Texture: none; texel data is ignored.
    // Draws an opaque solid color box using the uniform color's RGB only when
    // the uniform color's alpha is 255. Any lower alpha discards the pixel
    // without blending, leaving the destination untouched. RGB channels
    // brighter than 255 are clamped.
    inline bool solidAlphaTest( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        if( color.a != 255 )
            return false;

        *pDBuffer = 0xFF000000 |
            ((std::min)( color.r, 255u ) << 16) |
            ((std::min)( color.g, 255u ) << 8) |
            (std::min)( color.b, 255u );
        return true;
    }

    // Texture: none; texel data and alpha are ignored (use a 1x1 white texture).
    // Draws a solid color using the uniform color's RGB and alpha, ignoring the
    // texture. Zero alpha skips the pixel, 255 replaces the screen color, and
    // values in between blend over the existing color. Brightened colors are
    // clamped to 255 when written.
    inline bool solidAlphaBlend( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        bool written(false);

        if( color.a == 255 )
        {
            // Brightened colors can exceed 255. (std::min) keeps windows.h's min macro from expanding
            *pDBuffer = 0xFF000000 | ((std::min)( color.r, 255u ) << 16) | ((std::min)( color.g, 255u ) << 8) | (std::min)( color.b, 255u );
            written = true;
        }
        else if( color.a != 0 )
        {
            const __m128i zero = _mm_setzero_si128();

            // Lanes are in memory order: b, g, r, a
            const __m128i src = _mm_set_epi16( 0, 0, 0, 0, 0, (short)color.r, (short)color.g, (short)color.b );
            const __m128i dst = _mm_unpacklo_epi8( _mm_cvtsi32_si128( (int)*pDBuffer ), zero );
            const __m128i out = div255Epi16( _mm_add_epi16(
                _mm_mullo_epi16( src, _mm_set1_epi16( (short)color.a ) ),
                _mm_mullo_epi16( dst, _mm_set1_epi16( (short)(255 - color.a) ) ) ) );

            *pDBuffer = (uint32_t)_mm_cvtsi128_si32( _mm_packus_epi16( out, zero ) ) | 0xFF000000;
            written = true;
        }

        return written;
    }
}
