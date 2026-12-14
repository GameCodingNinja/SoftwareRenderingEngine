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
    // Default: write the texel as-is
    inline bool shaderDefault( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        *pDBuffer = texel;
        return true;
    }

    // Color modulation: multiply each channel by the uniform color
    inline bool shaderColorMod( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        uint32_t r = ((texel >> 16) & 0xFF) * color.r / 255;
        uint32_t g = ((texel >>  8) & 0xFF) * color.g / 255;
        uint32_t b = ( texel        & 0xFF) * color.b / 255;
        *pDBuffer = (255u << 24) | (r << 16) | (g << 8) | b;
        return true;
    }

    // Alpha test: only write fully opaque texels
    inline bool shaderAlphaTest( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        if( ((texel >> 24) & 0xFF) != 255 )
            return false;

        *pDBuffer = texel;
        return true;
    }

    // Color modulation
    inline bool shaderColorModulation( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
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

    // Example custom shader: grayscale
    inline bool shaderGrayscale( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
    {
        uint32_t r = (texel >> 16) & 0xFF;
        uint32_t g = (texel >>  8) & 0xFF;
        uint32_t b =  texel        & 0xFF;
        uint32_t gray = (r * 77 + g * 150 + b * 29) >> 8;
        *pDBuffer = (255u << 24) | (gray << 16) | (gray << 8) | gray;
        return true;
    }

    // Alpha blend: src * alpha + dst * (1 - alpha)
    inline bool shaderAlphaBlend( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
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

    // Color modulation + alpha blend using color.a as the blend factor
    inline bool shaderColorAlphaBlend( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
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

    // Tint and alpha blend for GUI art: rgb = min(texel.rgb * color.rgb, 255),
    // alpha = texel.a * color.a (color.a is the fade), then blend over the destination
    inline bool shaderTintAlphaBlend( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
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

    // tintAlphaBlend with bilinear filtering, for scaled or rotated GUI art (a filter shader).
    // Each texel is premultiplied by its alpha before filtering, so transparent texels add
    // no color fringe. The sample point moves half a texel to land between texel centers,
    // so 1:1 art (sampled at texel centers) stays sharp.
    inline bool shaderTintAlphaBlendBilinear( const uint32_t * pText, uint32_t textureW, uint32_t textureH, int64_t fixU, int64_t fixV, uint32_t * pDBuffer, const CColor<uint32_t> & color )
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
            // Tint as in shaderTintAlphaBlend (8.8, may exceed 1.0). Premultiplied color clamps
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

    // Solid color at color.a over the destination. The texel is not read.
    inline bool shaderSolidAlphaBlend( uint32_t texel, uint32_t * pDBuffer, uint32_t texU, uint32_t texV, const CColor<uint32_t> & color )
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
