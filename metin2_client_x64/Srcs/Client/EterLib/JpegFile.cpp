#include "StdAfx.h"
#include "JpegFile.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image.h>
#include <stb_image_write.h>

namespace
{
	struct SMemWriteCtx
	{
		unsigned char* dst;
		int capacity;
		int written;
	};

	void WriteToFileCb(void* context, void* data, int size)
	{
		FILE* fp = static_cast<FILE*>(context);
		if (fp && data && size > 0)
			fwrite(data, 1, static_cast<size_t>(size), fp);
	}

	void WriteToMemCb(void* context, void* data, int size)
	{
		SMemWriteCtx* ctx = static_cast<SMemWriteCtx*>(context);
		if (!ctx || !data || size <= 0)
			return;
		int avail = ctx->capacity - ctx->written;
		int toCopy = size < avail ? size : avail;
		if (toCopy > 0)
		{
			memcpy(ctx->dst + ctx->written, data, static_cast<size_t>(toCopy));
			ctx->written += toCopy;
		}
	}
}

int jpeg_save(unsigned char* data, int width, int height, int quality, const char* filename)
{
	if (!data || !filename || width <= 0 || height <= 0)
		return 0;
	return stbi_write_jpg(filename, width, height, 3, data, quality) ? 1 : 0;
}

int jpeg_save_to_file(unsigned char* data, int width, int height, int quality, FILE* fi)
{
	if (!data || !fi || width <= 0 || height <= 0)
		return 0;
	return stbi_write_jpg_to_func(WriteToFileCb, fi, width, height, 3, data, quality) ? 1 : 0;
}

int jpeg_save_to_mem(unsigned char* data, int width, int height, int quality, unsigned char* dest, int destsize)
{
	if (!data || !dest || width <= 0 || height <= 0 || destsize <= 0)
		return 0;
	SMemWriteCtx ctx{ dest, destsize, 0 };
	if (!stbi_write_jpg_to_func(WriteToMemCb, &ctx, width, height, 3, data, quality))
		return 0;
	return ctx.written;
}

int jpeg_load(const char* filename, unsigned char** dest, int* width, int* height)
{
	if (!filename || !dest || !width || !height)
		return 0;
	int w = 0, h = 0, comp = 0;
	unsigned char* pixels = stbi_load(filename, &w, &h, &comp, 3);
	if (!pixels)
		return 0;
	size_t bytes = static_cast<size_t>(w) * static_cast<size_t>(h) * 3;
	*dest = static_cast<unsigned char*>(malloc(bytes));
	if (!*dest)
	{
		stbi_image_free(pixels);
		return 0;
	}
	memcpy(*dest, pixels, bytes);
	stbi_image_free(pixels);
	*width = w;
	*height = h;
	return 1;
}

int jpeg_load_from_mem(unsigned char* _data, int size, unsigned char* dest, int width, int height)
{
	if (!_data || size <= 0 || !dest || width <= 0 || height <= 0)
		return 0;
	int w = 0, h = 0, comp = 0;
	unsigned char* pixels = stbi_load_from_memory(_data, size, &w, &h, &comp, 3);
	if (!pixels)
		return 0;
	int copyW = w < width ? w : width;
	int copyH = h < height ? h : height;
	for (int y = 0; y < copyH; ++y)
		memcpy(dest + static_cast<size_t>(y) * width * 3, pixels + static_cast<size_t>(y) * w * 3, static_cast<size_t>(copyW) * 3);
	stbi_image_free(pixels);
	return 1;
}
