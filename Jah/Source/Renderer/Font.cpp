#include "Font.h"

#include <ft2build.h>
#include FT_FREETYPE_H

namespace Jah {

	namespace {
		struct GlyphBitmap
		{
			char Character = 0;
			uint32_t Width = 0;
			uint32_t Height = 0;
			std::vector<uint8_t> Pixels;
			Glyph Info = 	{};
		};
	}

	Font::Font(const std::filesystem::path& filepath, uint32_t pixelSize)
		: m_PixelSize(pixelSize)
	{
		FT_Library ft;
		if (FT_Init_FreeType(&ft))
		{
			JAH_CORE_ERROR("Failed to initialize FreeType!");
			return;
		}

		FT_Face face;
		if (FT_New_Face(ft, filepath.string().c_str(), 0, &face))
		{
			JAH_CORE_ERROR("Failed to load font: {}", filepath.string());
			FT_Done_FreeType(ft);
			return;
		}

		FT_Set_Pixel_Sizes(face, 0, pixelSize);
		m_LineHeight = (float)(face->size->metrics.height >> 6);
		std::vector<GlyphBitmap> bitmaps;

		for (unsigned char c = 32; c < 127; c++)
		{
			if (FT_Load_Char(face, c, FT_LOAD_RENDER))
			{
				JAH_CORE_WARN("Failed to load glyph '{}'", (char)c);
				continue;
			}

			FT_GlyphSlot slot = face->glyph;

			GlyphBitmap& bitmap = bitmaps.emplace_back();
			bitmap.Character = (char)c;
			bitmap.Width = slot->bitmap.width;
			bitmap.Height = slot->bitmap.rows;
			bitmap.Info.Size = { (float)slot->bitmap.width, (float)slot->bitmap.rows };
			bitmap.Info.Bearing = { (float)slot->bitmap_left, (float)slot->bitmap_top };
			bitmap.Info.Advance = (float)(slot->advance.x >> 6);

			bitmap.Pixels.resize(bitmap.Width * bitmap.Height);
			for (uint32_t row = 0; row < bitmap.Height; row++)
			{
				memcpy(&bitmap.Pixels[row * bitmap.Width], slot->bitmap.buffer + row * slot->bitmap.pitch, bitmap.Width);
			}

			FT_Done_Face(face);
			FT_Done_FreeType(ft);

		}
	}
}