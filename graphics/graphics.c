#include "../softdraw/softdraw.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#include "graphics.h"

void setRect(sft_image* surface, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color)
{
	for (uint32_t iy = 0; iy < h; iy++)
		setLine(surface, x, y + iy, w, color);
}

void clearScreen(sft_image* surface, uint32_t color)
{
	setLine(surface, 0, 0, surface->width * surface->height, color);
}


void drawRect(sft_image* surface, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color)
{
	const int32_t border = 0;
	if (w < 0)
	{
		x += w;
		w = -w;
	}
	if (h < 0)
	{
		y += h;
		h = -h;
	}
	if (x < border)
	{
		w += x - border;
		x = border;
	}
	if (y < border)
	{
		h += y - border;
		y = border;
	}
	if (x >= surface->width - border || y >= surface->height - border || w <= 0 || h <= 0)
		return;
	if (x + w >= surface->width - border)
		w = surface->width - border - x;
	if (y + h >= surface->height - border)
		h = surface->height - border - y;

	setRect(surface, x, y, w, h, color);
}

void drawRectA(sft_image* surface, int32_t x, int32_t y, float alignX, float alignY, int32_t w, int32_t h, uint32_t color)
{
	drawRect(surface, x - w / 2.f - w * alignX / 2.f, y - h / 2.f - h * alignY / 2.f, w, h, color);
}

void drawRectOut(sft_image* surface, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t size, uint32_t color)
{
	drawRect(surface, x, y, w, size, color);
	drawRect(surface, x, y, size, h, color);
	drawRect(surface, x, y + h - size, w, size, color);
	drawRect(surface, x + w - size, y, size, h, color);
}

void drawRectOutA(sft_image* surface, int32_t x, int32_t y, float alignX, float alignY, int32_t w, int32_t h, uint32_t size, uint32_t color)
{
	drawRectOut(surface, x - w / 2.f - w * alignX / 2.f, y - h / 2.f - h * alignY / 2.f, w, h, size, color);
}


void drawCircle(sft_image* surface, int32_t x, int32_t y, uint32_t r, uint32_t color)
{
	if (r == 0)
		return;

	int32_t xx = x - r;
	int32_t yy = y - r;
	int32_t w = r * 2 + 1;
	int32_t h = w;
	const int32_t border = 0;
	if (xx < border)
	{
		w += xx - border;
		xx = border;
	}
	if (yy < border)
	{
		h += yy - border;
		yy = border;
	}
	if (xx >= surface->width - border || yy >= surface->height - border || w <= 0 || h <= 0)
		return;
	if (xx + w >= surface->width - border)
		w = surface->width - border - xx;
	if (yy + h >= surface->height - border)
		h = surface->height - border - yy;

	r *= r;

	for (int32_t iy = 0; iy < h; iy++)
	{
		int32_t yp = yy + iy;
		int32_t ypow = y - yp;
		ypow *= ypow;

		// Find end points of circle outline, then rectangle fill
		int32_t ixl = 0;
		for (; ixl < w; ixl++)
		{
			int32_t xpow = x - (xx + ixl);
			xpow *= xpow;
			int32_t dist = xpow + ypow;

			// Attempt at rounding after sqrt approx
			// Only needed at small sizes anyways
			// I have no idea how this actually helps
			dist &= ~0b11;
			if (dist <= r)
			//if (xpow + ypow <= r)
			//if (round(sqrtf(xpow + ypow)) <= r)
				break;
		}
		if (ixl == w)
			continue;

		int32_t ixr = w - 1;
		for (; ixr >= 0; ixr--)
		{
			int32_t xpow = x - (xx + ixr);
			xpow *= xpow;
			int32_t dist = xpow + ypow;
			dist &= ~0b11;
			if (dist <= r)
			//if (xpow + ypow <= r)
			//if (round(sqrtf(xpow + ypow)) <= r)
				break;
		}
		if (ixr == -1)
			continue;

		int32_t width = ixr + 1 - ixl;
		//printf("w:%3d l:%3d r:%3d\n", width, ixl, ixr);
		if (width > 0)
			setLine(surface, xx + ixl, yp, width, color);
	}
}

void drawCircleA(sft_image* surface, int32_t x, int32_t y, float alignX, float alignY, uint32_t r, uint32_t color)
{
	drawCircle(surface, x - r * alignX, y - r * alignY, r, color);
}

#include "bulletinV1_font.h"

int letterSpacing = 1;
int lineSpacing = 1;

void getTextSize(const char* text, uint32_t size, uint32_t* width, uint32_t* height)
{
	uint32_t w = 0;
	uint32_t h = 0;
	
	if (text)
	{
		h = (size ? font_h : font_h / 2);

		uint32_t x = 0;
		uint32_t y = (size ? font_h : font_h / 2);

		for (uint32_t i = 0; text[i]; i++)
		{
			if (text[i] == '\n')
			{
				if (x > w)
					w = x;
				y += (size ? font_h : font_h / 2) + lineSpacing;
				x = 0;
			}
			else
			{
				x += (size ? font_w : font_w / 2) + letterSpacing;
				h = y;
			}
		}
		if (x > w)
			w = x;
	}

	if (width)
		*width = w;
	if (height)
		*height = h;
}

void getTextSizeF(uint32_t size, uint32_t* width, uint32_t* height, const char* fmt, ...)
{
	va_list prf0, prf1;
	va_start(prf0, fmt);

	va_copy(prf1, prf0);
	int32_t len = vsnprintf(NULL, 0, fmt, prf0);
	va_end(prf0);

	if (len <= 100)
	{
		char smBuf[100];
		vsnprintf(smBuf, 100, fmt, prf1);
		getTextSize(smBuf, size, width, height);
	}
	else
	{
		char* buf = (char*)malloc(len);
		if (buf)
		{
			vsnprintf(buf, len, fmt, prf1);
			getTextSize(buf, size, width, height);
			free(buf);
		}
	}

	va_end(prf1);
}

static inline bool getArrayBit(const uint32_t array[], uint32_t i)
{
	uint32_t index = i >> 5;
	uint32_t shift = 31 - (i & 0b11111);
	return (array[index] >> shift) & 1;
}


void drawChar(sft_image* surface, int32_t x, int32_t y, uint32_t size, uint32_t color, char ch)
{
	const int border = 0;
	int width = surface->width;
	int height = surface->height;

	if (size)
	{
		int32_t index = (ch - ' ') * stride;

		// completely inside surface
		if (x >= border && y >= border &&
			x + size * font_w < width - border &&
			y + size * font_h < height - border)
		{
			for (int32_t fy = 0; fy < font_h; fy++)
				for (int32_t fx = 0; fx < font_w; fx++)
					if (getArrayBit(&font[index], fx + fy * font_w))
						for (int32_t ix = 0; ix < size; ix++)
							for (int32_t iy = 0; iy < size; iy++)
								setPixelUC(surface, x + fx * size + ix, y + fy * size + iy, color);
		}
		// partially outside surface
		else if (x + size * font_w >= border && y + size * font_h >= border &&
			x < width - border && y < height - border)
		{
			for (int32_t fy = 0; fy < font_h; fy++)
				for (int32_t fx = 0; fx < font_w; fx++)
					if (getArrayBit(&font[index], fx + fy * font_w))
						for (int32_t ix = 0; ix < size; ix++)
						{
							int32_t xp = x + fx * size + ix;
							if (xp >= 0 && xp < width)
								for (int32_t iy = 0; iy < size; iy++)
								{
									int32_t yp = y + fy * size + iy;
									if (yp >= 0 && yp < height)
										setPixelUC(surface, xp, yp, color);
								}
						}
		}
	}
	else // Hacky way of reducing text size, samples top left of 2x2 pixel section
	{
		int32_t index = (ch - ' ') * stride;

		// completely inside surface
		if (x >= border && y >= border &&
			x + font_w / 2 < surface->width - border &&
			y + font_h / 2 < surface->height - border)
		{
			for (int32_t fy = 0; fy < font_h; fy += 2)
				for (int32_t fx = 0; fx < font_w; fx += 2)
					if (getArrayBit(&font[index], fx + fy * font_w))
						setPixelUC(surface, x + fx / 2, y + fy / 2, color);
		}		
		// partially outside surface
		else if (x + font_w / 2 >= border && y + font_h / 2 >= border &&
			x < surface->width - border && y < surface->height - border)
		{
			for (int32_t fy = 0; fy < font_h; fy += 2)
			{
				int32_t yp = y + fy / 2;
				if (yp >= 0 && yp < surface->height)
					for (int32_t fx = 0; fx < font_w; fx += 2)
					{
						int32_t xp = x + fx / 2;
						if (xp >= 0 && xp < surface->width)
							if (getArrayBit(&font[index], fx + fy * font_w))
								setPixelUC(surface, xp, yp, color);
					}
			}
		}
	}
}

void drawCharA(sft_image* surface, int32_t x, int32_t y, float alignX, float alignY, uint32_t size, uint32_t color, char ch)
{
	drawChar(surface,
		x - (size ? size * font_w : font_w / 2) / 2.f - (size ? size * font_w : font_w / 2) / 2.f * alignX,
		y - (size ? size * font_h : font_h / 2) / 2.f - (size ? size * font_h : font_h / 2) / 2.f * alignY,
		size, color, ch);
}

void drawText(sft_image* surface, int32_t x, int32_t y, uint32_t size, uint32_t color, const char* text)
{
	int32_t xx = 0;
	int32_t yy = 0;
	for (int32_t i = 0; text[i]; i++)
	{
		if (text[i] == '\n')
		{
			xx = 0;
			yy += (size ? size * font_h : font_h / 2) + lineSpacing;
		}
		else if (text[i] < 127 && text[i] >= ' ')
		{
			drawChar(surface, x + xx, y + yy, size, color, text[i]);
			xx += (size ? size * font_w : font_w / 2) + letterSpacing;
		}
	}
}

void drawTextA(sft_image* surface, int32_t x, int32_t y, float alignX, float alignY, uint32_t size, uint32_t color, const char* text)
{
	uint32_t width, height;
	getTextSize(text, size, &width, &height);

	drawText(surface,
		x - width / 2.f - width / 2.f * alignX,
		y - height / 2.f - height / 2.f * alignY,
		size, color, text);
}

void drawTextF(sft_image* surface, int32_t x, int32_t y, int32_t size, uint32_t color, const char* fmt, ...)
{
	va_list prf0, prf1;
	va_start(prf0, fmt);

	va_copy(prf1, prf0);
	int32_t len = vsnprintf(NULL, 0, fmt, prf0);
	va_end(prf0);

	if (len <= 100)
	{
		char smBuf[100];
		vsnprintf(smBuf, 100, fmt, prf1);
		drawText(surface, x, y, size, color, smBuf);
	}
	else
	{
		char* buf = (char*)malloc(len);
		if (buf)
		{
			vsnprintf(buf, len, fmt, prf1);
			drawText(surface, x, y, size, color, buf);
			free(buf);
		}
	}

	va_end(prf1);
}

void drawTextFA(sft_image* surface, int32_t x, int32_t y, float alignX, float alignY, int32_t size, uint32_t color, const char* fmt, ...)
{
	va_list prf0, prf1;
	va_start(prf0, fmt);

	va_copy(prf1, prf0);
	int32_t len = vsnprintf(NULL, 0, fmt, prf0);
	va_end(prf0);

	if (len <= 100)
	{
		char smBuf[100];
		vsnprintf(smBuf, 100, fmt, prf1);
		drawTextA(surface, x, y, alignX, alignY, size, color, smBuf);
	}
	else
	{
		char* buf = (char*)malloc(len);
		if (buf)
		{
			vsnprintf(buf, len, fmt, prf1);
			drawTextA(surface, x, y, alignX, alignY, size, color, buf);
			free(buf);
		}
	}

	va_end(prf1);
}


void drawTextFn(sft_image* surface, int32_t x, int32_t y, uint32_t size, uint32_t color,
	void(before)(sft_image*, int32_t, int32_t, int32_t, int32_t, char, void*), void* data, const char* text)
{
	int32_t xx = 0;
	int32_t yy = 0;
	for (int32_t i = 0; text[i]; i++)
	{
		if (before)	before(surface, x + xx, y + yy, size * font_w, size * font_h, text[i], data);
		if (text[i] == '\n')
		{
			xx = 0;
			yy += (size ? size * font_h : font_h / 2);
		}
		else if (text[i] < 127 && text[i] >= ' ')
		{
			drawChar(surface, x + xx, y + yy, size, color, text[i]);
			xx += (size ? size * font_w : font_w / 2);
		}
	}
}

void drawTextAFn(sft_image* surface, int32_t x, int32_t y, float alignX, float alignY, uint32_t size, uint32_t color,
	void(before)(sft_image*, int32_t, int32_t, int32_t, int32_t, char, void*), void* data, const char* text)
{
	uint32_t width, height;
	getTextSize(text, size, &width, &height);

	drawTextFn(surface,
		x - width / 2.f - width / 2.f * alignX,
		y - height / 2.f - height / 2.f * alignY,
		size, color, before, data, text);
}

void drawTextFFn(sft_image* surface, int32_t x, int32_t y, int32_t size, uint32_t color,
	void(before)(sft_image*, int32_t, int32_t, int32_t, int32_t, char, void*), void* data, const char* fmt, ...)
{
	va_list prf0, prf1;
	va_start(prf0, fmt);

	va_copy(prf1, prf0);
	int32_t len = vsnprintf(NULL, 0, fmt, prf0);
	va_end(prf0);

	if (len <= 100)
	{
		char smBuf[100];
		vsnprintf(smBuf, 100, fmt, prf1);
		drawTextFn(surface, x, y, size, color, before, data, smBuf);
	}
	else
	{
		char* buf = (char*)malloc(len);
		if (buf)
		{
			vsnprintf(buf, len, fmt, prf1);
			drawTextFn(surface, x, y, size, color, before, data, buf);
			free(buf);
		}
	}

	va_end(prf1);
}

void drawTextFAFn(sft_image* surface, int32_t x, int32_t y, float alignX, float alignY, int32_t size, uint32_t color,
	void(before)(sft_image*, int32_t, int32_t, int32_t, int32_t, char, void*), void* data, const char* fmt, ...)
{
	va_list prf0, prf1;
	va_start(prf0, fmt);

	va_copy(prf1, prf0);
	int32_t len = vsnprintf(NULL, 0, fmt, prf0);
	va_end(prf0);

	if (len <= 100)
	{
		char smBuf[100];
		vsnprintf(smBuf, 100, fmt, prf1);
		drawTextAFn(surface, x, y, alignX, alignY, size, color, before, data, smBuf);
	}
	else
	{
		char* buf = (char*)malloc(len);
		if (buf)
		{
			vsnprintf(buf, len, fmt, prf1);
			drawTextAFn(surface, x, y, alignX, alignY, size, color, before, data, buf);
			free(buf);
		}
	}

	va_end(prf1);
}


#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

sft_image loadImage(const char* filename)
{
	sft_image bmp = { 0 };

	int width = 0, height = 0, trash = 4;
	bmp.pixels = (uint32_t*)stbi_load(filename, &width, &height, &trash, 4);
	if (bmp.pixels)
	{
		for (uint32_t y = 0; y < height; y++)
			for (uint32_t x = 0; x < width; x++)
			{
				RGB color = *(RGB*)&bmp.pixels[x + y * width];
				bmp.pixels[x + y * width] = rgba(color.r, color.g, color.b, color.a);
			}
		bmp.width = width;
		bmp.height = height;
	}

	return bmp;
}


void drawImage(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height)
{
	bool revW = false;
	if (width < 0)
	{
		revW = true;
		destX += width;
		width = -width;
	}
	bool revH = false;
	if (height < 0)
	{
		revH = true;
		destY += height;
		height = -height;
	}

	if (width > surface->width)
		width = surface->width;
	if (height > surface->height)
		height = surface->height;

	if (destX < 0)
	{
		srcX -= destX;
		width += destX;
		destX = 0;
	}
	if (destY < 0)
	{
		srcY -= destY;
		height += destY;
		destY = 0;
	}

	if (destX >= surface->width || destY >= surface->height)
		return;

	if (destX + width >= surface->width)
		width += surface->width - (destX + width);
	if (destY + height >= surface->height)
		height += surface->height - (destY + height);

	if (width <= 0 || height <= 0)
		return;

	if (!revW)
	{
		if (!revH) // normal
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(x + srcX) + (y + srcY) * image->width];
					setPixelUC(surface, x + destX, y + destY, pixel);
				}
		}
		else
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(x + srcX) + (image->height - 1 - (y + srcY)) * image->width];
					setPixelUC(surface, x + destX, y + destY, pixel);
				}
		}
	}
	else
	{
		if (!revH)
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(image->width - 1 - (x + srcX)) + (y + srcY) * image->width];
					setPixelUC(surface, x + destX, y + destY, pixel);
				}
		}
		else
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(image->width - 1 - (x + srcX)) + (image->height - 1 - (y + srcY)) * image->width];
					setPixelUC(surface, x + destX, y + destY, pixel);
				}
		}
	}
}

void drawImageA(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height, float alignX, float alignY)
{
	drawImage(surface, image, destX - width / 2 - width / 2.f * alignX,
		destY - height / 2 - height / 2.f * alignY, srcX, srcY, width, height);
}

void drawImageFn(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height,
	void(pixelFn)(sft_image* surface, int32_t px, int32_t py,
		int32_t tx, int32_t ty, int32_t width, int32_t height, uint32_t color, void* data), void* data)
{
	bool revW = false;
	if (width < 0)
	{
		revW = true;
		destX += width;
		width = -width;
	}
	bool revH = false;
	if (height < 0)
	{
		revH = true;
		destY += height;
		height = -height;
	}

	if (width > surface->width)
		width = surface->width;
	if (height > surface->height)
		height = surface->height;

	if (destX < 0)
	{
		srcX -= destX;
		width += destX;
		destX = 0;
	}
	if (destY < 0)
	{
		srcY -= destY;
		height += destY;
		destY = 0;
	}

	if (destX >= surface->width || destY >= surface->height)
		return;

	if (destX + width >= surface->width)
		width += surface->width - (destX + width);
	if (destY + height >= surface->height)
		height += surface->height - (destY + height);

	if (width <= 0 || height <= 0)
		return;

	if (!revW)
	{
		if (!revH) // normal
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(x + srcX) + (y + srcY) * image->width];
					if (pixelFn) pixelFn(surface, x + destX, y + destY, x + srcX, y + srcY, 
						image->width, image->height, pixel, data);
				}
		}
		else
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(x + srcX) + (image->height - 1 - (y + srcY)) * image->width];
					if (pixelFn) pixelFn(surface, x + destX, y + destY, x + srcX, image->height - 1 - (y + srcY),
						image->width, image->height, pixel, data);
				}
		}
	}
	else
	{
		if (!revH)
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(image->width - 1 - (x + srcX)) + (y + srcY) * image->width];
					if (pixelFn) pixelFn(surface, x + destX, y + destY, image->width - 1 - (x + srcX),
						y + srcY, image->width, image->height, pixel, data);
				}
		}
		else
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(image->width - 1 - (x + srcX)) + (image->height - 1 - (y + srcY)) * image->width];
					if (pixelFn) pixelFn(surface, x + destX, y + destY,
						image->width - 1 - (x + srcX), image->height - 1 - (y + srcY), 
						image->width, image->height, pixel, data);
				}
		}
	}
}

void drawImageFnA(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height, float alignX, float alignY,
	void(pixelFn)(sft_image* surface, int32_t px, int32_t py, 
		int32_t tx, int32_t ty, int32_t width, int32_t height, uint32_t color, void* data), void* data)
{
	drawImageFn(surface, image, destX - width / 2 - width / 2.f * alignX,
		destY - height / 2 - height / 2.f * alignY, srcX, srcY, width, height, pixelFn, data);
}

void drawImageFnNC(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height,
	void(pixelFn)(sft_image* surface, int32_t px, int32_t py,
		int32_t tx, int32_t ty, int32_t width, int32_t height, uint32_t color, void* data), void* data)
{
	bool revW = false;
	if (width < 0)
	{
		revW = true;
		destX += width;
		width = -width;
	}
	bool revH = false;
	if (height < 0)
	{
		revH = true;
		destY += height;
		height = -height;
	}

	if (!revW)
	{
		if (!revH) // normal
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(x + srcX) + (y + srcY) * image->width];
					if (pixelFn) pixelFn(surface, x + destX, y + destY, x + srcX, y + srcY,
						image->width, image->height, pixel, data);
				}
		}
		else
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(x + srcX) + (image->height - 1 - (y + srcY)) * image->width];
					if (pixelFn) pixelFn(surface, x + destX, y + destY, x + srcX, image->height - 1 - (y + srcY),
						image->width, image->height, pixel, data);
				}
		}
	}
	else
	{
		if (!revH)
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(image->width - 1 - (x + srcX)) + (y + srcY) * image->width];
					if (pixelFn) pixelFn(surface, x + destX, y + destY, image->width - 1 - (x + srcX),
						y + srcY, image->width, image->height, pixel, data);
				}
		}
		else
		{
			for (uint32_t y = 0; y < height; y++)
				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t pixel = image->pixels[(image->width - 1 - (x + srcX)) + (image->height - 1 - (y + srcY)) * image->width];
					if (pixelFn) pixelFn(surface, x + destX, y + destY,
						image->width - 1 - (x + srcX), image->height - 1 - (y + srcY),
						image->width, image->height, pixel, data);
				}
		}
	}
}

void drawImageFnANC(sft_image* surface, sft_image* image, int32_t destX, int32_t destY,
	int32_t srcX, int32_t srcY, int32_t width, int32_t height, float alignX, float alignY,
	void(pixelFn)(sft_image* surface, int32_t px, int32_t py,
		int32_t tx, int32_t ty, int32_t width, int32_t height, uint32_t color, void* data), void* data)
{
	drawImageFnNC(surface, image, destX - width / 2 - width / 2.f * alignX,
		destY - height / 2 - height / 2.f * alignY, srcX, srcY, width, height, pixelFn, data);
}