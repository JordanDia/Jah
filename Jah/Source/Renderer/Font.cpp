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
			Glyph Info{};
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
		}

		FT_Done_Face(face);
		FT_Done_FreeType(ft);

		// Pass 2: shelf-pack the bitmaps left to right into rows of a fixed-width atlas
		constexpr uint32_t atlasWidth = 1024;
		constexpr uint32_t padding = 2;

		uint32_t penX = padding;
		uint32_t penY = padding;
		uint32_t shelfHeight = 0;
		std::vector<glm::uvec2> positions(bitmaps.size());
		for (std::size_t i = 0; i < bitmaps.size(); i++)
		{
			if (penX + bitmaps[i].Width + padding > atlasWidth)
			{
				penX = padding;
				penY += shelfHeight + padding;
				shelfHeight = 0;
			}

			positions[i] = { penX, penY };
			penX += bitmaps[i].Width + padding;
			shelfHeight = std::max(shelfHeight, bitmaps[i].Height);
		}
		const uint32_t atlasHeight = penY + shelfHeight + padding;

		// Pass 3: copy each bitmap into the atlas and work out its texture coordinates
		std::vector<uint8_t> atlas(atlasWidth * atlasHeight, 0);
		for (std::size_t i = 0; i < bitmaps.size(); i++)
		{
			GlyphBitmap& bitmap = bitmaps[i];
			const glm::vec2 pos = positions[i];

			for (uint32_t row = 0; row < bitmap.Height; row++)
			{
				memcpy(&atlas[(pos.y + row) * atlasWidth + pos.x], &bitmap.Pixels[row * bitmap.Width], bitmap.Width);
			}

			bitmap.Info.TexCoordMin = { (float)pos.x / atlasWidth, (float)(pos.y + bitmap.Height) / atlasHeight };
			bitmap.Info.TexCoordMax = { (float)(pos.x + bitmap.Width) / atlasWidth, (float)pos.y / atlasHeight };

			m_Glyphs[bitmap.Character] = bitmap.Info;
		}

		m_AtlasTexture = CreateShared<Texture2D>(atlasWidth, atlasHeight, TextureFormat::Red);
		m_AtlasTexture->SetData(atlas.data(), (uint32_t)atlas.size());

		JAH_CORE_INFO("Loaded font {} ({} glyphs, {}x{} atlas)", filepath.filename().string(), m_Glyphs.size(), atlasWidth, atlasHeight);
	
	}

    const Glyph *Font::GetGlyph(char c) const
    {
		auto it = m_Glyphs.find(c);
        return it != m_Glyphs.end() ? &it->second : nullptr;
    }

    Shared<Font> Font::GetDefault()
    {
        static Shared<Font> s_Default = CreateShared<Font>("Assets/Fonts/Roboto/Roboto-Regular.ttf");
		return s_Default;
    }
}