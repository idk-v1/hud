#pragma once

#include "../softdraw/softdraw.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>


#ifdef __cplusplus
#define PIXEL_FN extern "C" 
#else
#define PIXEL_FN
#endif

#ifdef __cplusplus
struct RGB { Uint8 r, g, b, a; };
#else
typedef struct RGB { uint8_t r, g, b, a; } RGB;
#endif

// Converts from rgb to the system pixel format
static inline uint32_t rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
	uint32_t ret = 0;
	ret |= (uint32_t)(a) << 24;
	ret |= (uint32_t)(r) << 16;
	ret |= (uint32_t)(g) <<  8;
	ret |= (uint32_t)(b) <<  0;
	return ret;
}

// Not recommended for use, sets pixel without bounds checking
inline void setPixelUC(sft_image* surface, uint32_t x, uint32_t y, uint32_t color)
{
	((uint32_t*)surface->pixels)[x + y * surface->width] = color;
}

// Not recomented for use, used as backup for setline speedup if no SSE
inline void setPixel2UC(sft_image* surface, uint32_t x, uint32_t y, uint64_t color)
{
	*((uint64_t*)&((uint32_t*)surface->pixels)[x + y * surface->width]) = color;
}

// Sets pixel with bounds checking
// Use this first for testing, then if all out of bounds cases are covered, use unchecked
inline void setPixel(sft_image* surface, uint32_t x, uint32_t y, uint32_t color)
{
	if (x < (uint32_t)surface->width && y < (uint32_t)surface->height)
		setPixelUC(surface, x, y, color);
	//else
		//printf("Pixel out of bounds (%d %d)\n", x - (int32_t)surface->w, y - (int32_t)surface->h);
}

inline uint32_t getPixelUC(sft_image* surface, uint32_t x, uint32_t y)
{
	return ((uint32_t*)surface->pixels)[x + y * surface->width];
}

inline uint32_t getPixel(sft_image* surface, uint32_t x, uint32_t y)
{
	if (x < (uint32_t)surface->width && y < (uint32_t)surface->height)
		return getPixelUC(surface, x, y);
	//else
		//printf("Pixel out of bounds (%d %d)\n", x - (int32_t)surface->w, y - (int32_t)surface->h);
}

#ifdef __GNUC__
#define DECLARE_ALIGNED(t, v, a) t __attribute__((aligned(a))) v
#elif defined(_MSC_VER)
#define DECLARE_ALIGNED(t, v, a) __declspec(align(a)) t v
#else
#define DECLARE_ALIGNED(t, v, a) t v
#endif

#ifdef USE_SSE
#include <immintrin.h>

#if defined(_MSC_VER) && !defined(__clang__)
#define SSE_BEGIN \
    __m128 c128; \
    c128.m128_u32[0] = color; \
    c128.m128_u32[1] = color; \
    c128.m128_u32[2] = color; \
    c128.m128_u32[3] = color;
#else
#define SSE_BEGIN \
    __m128 c128; \
    DECLARE_ALIGNED(uint32_t, cccc[4], 16); \
    cccc[0] = color; \
    cccc[1] = color; \
    cccc[2] = color; \
    cccc[3] = color; \
    c128 = *(__m128 *)cccc;
#endif
#else
#define SSE_BEGIN
#endif

// Unrolled loops, I'm sorry
#ifdef USE_SSE
inline static void setHLine64(sft_image* surface, uint32_t x, uint32_t y, __m128 color)
{
	// extreme alignment needed to not crash (16 bytes)
	// https://www.intel.com/content/www/us/en/docs/intrinsics-guide/index.html#text=_mm_stream_ps&ig_expand=6562
	// make sure caller passes aligned values
	uint32_t* pixels = ((uint32_t*)surface->pixels + (x + y * surface->width));
	_mm_stream_ps((float*)(pixels + 0), color);
	_mm_stream_ps((float*)(pixels + 4), color);
	_mm_stream_ps((float*)(pixels + 8), color);
	_mm_stream_ps((float*)(pixels + 12), color);
	_mm_stream_ps((float*)(pixels + 16), color);
	_mm_stream_ps((float*)(pixels + 20), color);
	_mm_stream_ps((float*)(pixels + 24), color);
	_mm_stream_ps((float*)(pixels + 28), color);
	_mm_stream_ps((float*)(pixels + 32), color);
	_mm_stream_ps((float*)(pixels + 36), color);
	_mm_stream_ps((float*)(pixels + 40), color);
	_mm_stream_ps((float*)(pixels + 44), color);
	_mm_stream_ps((float*)(pixels + 48), color);
	_mm_stream_ps((float*)(pixels + 52), color);
	_mm_stream_ps((float*)(pixels + 56), color);
	_mm_stream_ps((float*)(pixels + 60), color);
}

inline static void setHLine32(sft_image* surface, uint32_t x, uint32_t y, __m128 color)
{
	uint32_t* pixels = &(((uint32_t*)surface->pixels)[x + y * surface->width]);
	_mm_stream_ps((float*)(pixels + 0), color);
	_mm_stream_ps((float*)(pixels + 4), color);
	_mm_stream_ps((float*)(pixels + 8), color);
	_mm_stream_ps((float*)(pixels + 12), color);
	_mm_stream_ps((float*)(pixels + 16), color);
	_mm_stream_ps((float*)(pixels + 20), color);
	_mm_stream_ps((float*)(pixels + 24), color);
	_mm_stream_ps((float*)(pixels + 28), color);
}

inline static void setHLine16(sft_image* surface, uint32_t x, uint32_t y, __m128 color)
{
	uint32_t* pixels = &(((uint32_t*)surface->pixels)[x + y * surface->width]);
	_mm_stream_ps((float*)(pixels + 0), color);
	_mm_stream_ps((float*)(pixels + 4), color);
	_mm_stream_ps((float*)(pixels + 8), color);
	_mm_stream_ps((float*)(pixels + 12), color);
}

inline static void setHLine8(sft_image* surface, uint32_t x, uint32_t y, __m128 color)
{
	uint32_t* pixels = &(((uint32_t*)surface->pixels)[x + y * surface->width]);
	_mm_stream_ps((float*)(pixels + 0), color);
	_mm_stream_ps((float*)(pixels + 4), color);
}
#else
inline static void setHLine64(sft_image* surface, uint32_t x, uint32_t y, uint64_t color)
{
	setPixel2UC(surface, x + 0, y, color);
	setPixel2UC(surface, x + 2, y, color);
	setPixel2UC(surface, x + 4, y, color);
	setPixel2UC(surface, x + 6, y, color);
	setPixel2UC(surface, x + 8, y, color);
	setPixel2UC(surface, x + 10, y, color);
	setPixel2UC(surface, x + 12, y, color);
	setPixel2UC(surface, x + 14, y, color);
	setPixel2UC(surface, x + 16, y, color);
	setPixel2UC(surface, x + 18, y, color);
	setPixel2UC(surface, x + 20, y, color);
	setPixel2UC(surface, x + 22, y, color);
	setPixel2UC(surface, x + 24, y, color);
	setPixel2UC(surface, x + 26, y, color);
	setPixel2UC(surface, x + 28, y, color);
	setPixel2UC(surface, x + 30, y, color);
	setPixel2UC(surface, x + 32, y, color);
	setPixel2UC(surface, x + 34, y, color);
	setPixel2UC(surface, x + 36, y, color);
	setPixel2UC(surface, x + 38, y, color);
	setPixel2UC(surface, x + 40, y, color);
	setPixel2UC(surface, x + 42, y, color);
	setPixel2UC(surface, x + 44, y, color);
	setPixel2UC(surface, x + 46, y, color);
	setPixel2UC(surface, x + 48, y, color);
	setPixel2UC(surface, x + 50, y, color);
	setPixel2UC(surface, x + 52, y, color);
	setPixel2UC(surface, x + 54, y, color);
	setPixel2UC(surface, x + 56, y, color);
	setPixel2UC(surface, x + 58, y, color);
	setPixel2UC(surface, x + 60, y, color);
	setPixel2UC(surface, x + 62, y, color);
}

inline static void setHLine32(sft_image* surface, uint32_t x, uint32_t y, uint64_t color)
{
	setPixel2UC(surface, x + 0, y, color);
	setPixel2UC(surface, x + 2, y, color);
	setPixel2UC(surface, x + 4, y, color);
	setPixel2UC(surface, x + 6, y, color);
	setPixel2UC(surface, x + 8, y, color);
	setPixel2UC(surface, x + 10, y, color);
	setPixel2UC(surface, x + 12, y, color);
	setPixel2UC(surface, x + 14, y, color);
	setPixel2UC(surface, x + 16, y, color);
	setPixel2UC(surface, x + 18, y, color);
	setPixel2UC(surface, x + 20, y, color);
	setPixel2UC(surface, x + 22, y, color);
	setPixel2UC(surface, x + 24, y, color);
	setPixel2UC(surface, x + 26, y, color);
	setPixel2UC(surface, x + 28, y, color);
	setPixel2UC(surface, x + 30, y, color);
}

inline static void setHLine16(sft_image* surface, uint32_t x, uint32_t y, uint64_t color)
{
	setPixel2UC(surface, x + 0, y, color);
	setPixel2UC(surface, x + 2, y, color);
	setPixel2UC(surface, x + 4, y, color);
	setPixel2UC(surface, x + 6, y, color);
	setPixel2UC(surface, x + 8, y, color);
	setPixel2UC(surface, x + 10, y, color);
	setPixel2UC(surface, x + 12, y, color);
	setPixel2UC(surface, x + 14, y, color);
}

inline static void setHLine8(sft_image* surface, uint32_t x, uint32_t y, uint64_t color)
{
	setPixel2UC(surface, x + 0, y, color);
	setPixel2UC(surface, x + 2, y, color);
	setPixel2UC(surface, x + 4, y, color);
	setPixel2UC(surface, x + 6, y, color);
}
#endif

// Not recommended for use, used internally to fill a row at a time
// Not bounds checked
inline static void setLine(sft_image* surface, uint32_t x, uint32_t y, uint32_t w, uint32_t color)
{
	uint64_t color64 = color | (uint64_t)color << 32;
#ifdef USE_SSE
	SSE_BEGIN;
#endif

	int32_t align = (4 - ((x + y * surface->width) & 0b11)) & 0b11;
	for (int32_t i = 0; i < align && i < w; i++)
		setPixelUC(surface, x + i, y, color);

	for (uint32_t ix = align; ix < w;)
	{
		int32_t width = w - ix;
		if (width >= 64)
		{
#ifdef USE_SSE
			setHLine64(surface, ix + x, y, c128);
#else
			setHLine64(surface, ix + x, y, color64);
#endif
			ix += 64;
		}
		else if (width >= 32)
		{
#ifdef USE_SSE
			setHLine32(surface, ix + x, y, c128);
#else
			setHLine32(surface, ix + x, y, color64);
#endif
			ix += 32;
		}
		else if (width >= 16)
		{
#ifdef USE_SSE
			setHLine16(surface, ix + x, y, c128);
#else
			setHLine16(surface, ix + x, y, color64);
#endif
			ix += 16;
		}
		else if (width >= 8)
		{
#ifdef USE_SSE
			setHLine8(surface, ix + x, y, c128);
#else
			setHLine8(surface, ix + x, y, color64);
#endif
			ix += 8;
		}
		else if (width >= 4)
		{
			setPixel2UC(surface, x + 0 + ix, y, color64);
			setPixel2UC(surface, x + 2 + ix, y, color64);
			ix += 4;
		}
		else if (width >= 2)
		{
			setPixel2UC(surface, x + ix, y, color64);
			ix += 2;
		}
		else
		{
			setPixelUC(surface, x + ix, y, color);
			ix++;
		}
	}
}


// Sets rect of pixels, NOT bounds checked
// Only use if you are sure this will always be in bounds
PIXEL_FN void setRect(sft_image* surface, uint32_t x, uint32_t y,
	uint32_t w, uint32_t h, uint32_t color);

// Sets the entire screen to a color
PIXEL_FN void clearScreen(sft_image* surface, uint32_t color);

// Sets a rect of pixels, will flip if needed and clips
// Negative width or height work as expected
PIXEL_FN void drawRect(sft_image* surface, int32_t x, int32_t y,
	int32_t w, int32_t h, uint32_t color);

// Sets a rect of pixels, will flip if needed and clips
// Negative width or height work as expected
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawRectA(sft_image* surface, int32_t x, int32_t y,
	float alignX, float alignY, int32_t w, int32_t h, uint32_t color);

// Draws 4 rects around a rect, not filling in
// Size is thickness of outline, moving inward
PIXEL_FN void drawRectOut(sft_image* surface, int32_t x, int32_t y,
	int32_t w, int32_t h, uint32_t size, uint32_t color);

// Draws 4 rects around a rect, not filling in
// Size is thickness of outline, moving inward
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawRectOutA(sft_image* surface, int32_t x, int32_t y,
	float alignX, float alignY, int32_t w, int32_t h, uint32_t size, uint32_t color);


// Draws circle, clipped
// R is radius, due to being ints, circle can't have odd center, r*2 is always even
// Having diameter felt weird
PIXEL_FN void drawCircle(sft_image* surface, int32_t x, int32_t y, uint32_t r, uint32_t color);

// Draws circle, clipped
// R is radius, due to being ints, circle can't have odd center, r*2 is always even
// Having diameter felt weird
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawCircleA(sft_image* surface, int32_t x, int32_t y,
	float alignX, float alignY, uint32_t r, uint32_t color);


// It's fine to change these
// Default: 1 pixel
extern int letterSpacing; // Spacing between characters
extern int lineSpacing; // Spacing between lines

// Gets the bounds of text if it were to be drawn
// Pass a pointer to as width and height to get the data
PIXEL_FN void getTextSize(const char* text, uint32_t size, uint32_t* width, uint32_t* height);

// Gets the bounds of text if it were to be drawn
// Pass a pointer to as width and height to get the data
// Printf formatted text
PIXEL_FN void getTextSizeF(uint32_t size, uint32_t* width, uint32_t* height, const char* fmt, ...);

// Draws a single character
// Used internally, but it's fine to use
// Clipped
PIXEL_FN void drawChar(sft_image* surface, int32_t x, int32_t y, uint32_t size,
	uint32_t color, char ch);

// Draws a single character
// Used internally, but it's fine to use
// Clipped
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawCharA(sft_image* surface, int32_t x, int32_t y,
	float alignX, float alignY, uint32_t size, uint32_t color, char ch);

// Draws a string
// Clipped
PIXEL_FN void drawText(sft_image* surface, int32_t x, int32_t y, uint32_t size,
	uint32_t color, const char* text);

// Draws a string
// Clipped
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawTextA(sft_image* surface, int32_t x, int32_t y,
	float alignX, float alignY, uint32_t size, uint32_t color, const char* text);

// Draws a string
// Clipped
// Uses printf format for text
PIXEL_FN void drawTextF(sft_image* surface, int32_t x, int32_t y, int32_t size,
	uint32_t color, const char* fmt, ...);

// Draws a string
// Clipped
// Uses printf format for text
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawTextFA(sft_image* surface, int32_t x, int32_t y,
	float alignX, float alignY, int32_t size, uint32_t color, const char* fmt, ...);

// Draws a string
// Clipped
// Pass a function to be called before the char is drawn
// Pass a void pointer as data to access in the function
// Use: drawing a more accurate background behind text
PIXEL_FN void drawTextFn(sft_image* surface, int32_t x, int32_t y, uint32_t size, uint32_t color,
	void(before)(sft_image*, int32_t, int32_t, int32_t, int32_t, char, void*), 
	void* data, const char* text);

// Draws a string
// Clipped
// Pass a function to be called before the char is drawn
// Pass a void pointer as data to access in the function
// Use: drawing a more accurate background behind text
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawTextAFn(sft_image* surface, int32_t x, int32_t y,
	float alignX, float alignY, uint32_t size, uint32_t color,
	void(before)(sft_image*, int32_t, int32_t, int32_t, int32_t, char, void*),
	void* data, const char* text);


// Draws a string
// Clipped
// Pass a function to be called before the char is drawn
// Pass a void pointer as data to access in the function
// Use: drawing a more accurate background behind text
// Uses printf format for text
PIXEL_FN void drawTextFFn(sft_image* surface, int32_t x, int32_t y, int32_t size, uint32_t color,
	void(before)(sft_image*, int32_t, int32_t, int32_t, int32_t, char, void*),
	void* data, const char* fmt, ...);

// Draws a string
// Clipped
// Pass a function to be called before the char is drawn
// Pass a void pointer as data to access in the function
// Use: drawing a more accurate background behind text
// Uses printf format for text
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawTextFAFn(sft_image* surface, int32_t x, int32_t y,
	float alignX, float alignY, int32_t size, uint32_t color,
	void(before)(sft_image*, int32_t, int32_t, int32_t, int32_t, char, void*),
	void* data, const char* fmt, ...);


// Loads an image
// Use freeImage() when done
PIXEL_FN sft_image loadImage(const char* filename);


// Draws an image
// dest is where on the screen it will be drawn
// src is the image position to copy from, spritesheet coordinates stuff
// width and height are the max size to be drawn, bounds checking will be done
// Negative width or height will reverse the image in that direction
PIXEL_FN void drawImage(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height);

// Draws an image
// dest is where on the screen it will be drawn
// src is the image position to copy from, spritesheet coordinates stuff
// width and height are the max size to be drawn, bounds checking will be done
// Negative width or height will reverse the image in that direction
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawImageA(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height, float alignX, float alignY);

// Draws an image
// dest is where on the screen it will be drawn
// src is the image position to copy from, spritesheet coordinates stuff
// width and height are the max size to be drawn, bounds checking will be done
// Negative width or height will reverse the image in that direction
// Pass a function to call at every pixel, kind of like a shader
// This will clip the image, so if you need to offset pixels, use drawImageFnNC()
PIXEL_FN void drawImageFn(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height,
	void(pixelFn)(sft_image* surface, int32_t px, int32_t py,
		int32_t tx, int32_t ty, int32_t width, int32_t height, uint32_t color, void* data), void* data);

// Draws an image
// dest is where on the screen it will be drawn
// src is the image position to copy from, spritesheet coordinates stuff
// width and height are the max size to be drawn, bounds checking will be done
// Negative width or height will reverse the image in that direction
// Pass a function to call at every pixel, kind of like a shader
// This will clip the image, so if you need to offset pixels, use drawImageFnNC()
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawImageFnA(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height, float alignX, float alignY,
	void(pixelFn)(sft_image* surface, int32_t px, int32_t py,
		int32_t tx, int32_t ty, int32_t width, int32_t height, uint32_t color, void* data), void* data);

// Draws an image
// dest is where on the screen it will be drawn
// src is the image position to copy from, spritesheet coordinates stuff
// width and height are the max size to be drawn, bounds checking will be done
// Negative width or height will reverse the image in that direction
// Pass a function to call at every pixel, kind of like a shader
// This is NOT bounds checked, make sure 0 <= x < surface->w and 0 <= y surface->h
PIXEL_FN void drawImageFnNC(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height,
	void(pixelFn)(sft_image* surface, int32_t px, int32_t py,
		int32_t tx, int32_t ty, int32_t width, int32_t height, uint32_t color, void* data), void* data);

// Draws an image
// dest is where on the screen it will be drawn
// src is the image position to copy from, spritesheet coordinates stuff
// width and height are the max size to be drawn, bounds checking will be done
// Negative width or height will reverse the image in that direction
// Pass a function to call at every pixel, kind of like a shader
// This is NOT bounds checked, make sure 0 <= x < surface->w and 0 <= y surface->h
// Aligned: 0 0 means centered, -1 -1 means origin is top left, 1 1 is bottom right
PIXEL_FN void drawImageFnANC(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height, float alignX, float alignY,
	void(pixelFn)(sft_image* surface, int32_t px, int32_t py,
		int32_t tx, int32_t ty, int32_t width, int32_t height, uint32_t color, void* data), void* data);