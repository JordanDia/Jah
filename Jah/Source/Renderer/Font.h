#pragma once
#include <filesystem>
#include <vector>
#include <unordered_map>
#include "Texture.h"



namespace Jah {

	struct Glyph
	{

		glm::vec2 Size;
		glm::vec2 Bearing;
		float Advance;
		
		glm::vec2 TexCoordMin;
		glm::vec2 TexCoordMax;
	};

	class Font
	{
	public:		
		
		Font(const std::filesystem::path& filepath, uint32_t pixelSize);

		const Glyph* GetGlyph(char c);

		const Shared<Texture2D>& GetAtlasTexture() const { return m_AtlasTexture; }
		uint32_t GetPixelSize() const { return m_PixelSize; }
		float GetLineHeight() const { return m_LineHeight; }

		static Shared<Font> GetDefault();

	private:
		void LoadFromFile();

	private:

		uint32_t m_PixelSize = 0;
		float m_LineHeight = 0.0f;
		std::unordered_map<char, Glyph> m_Glyphs;
		Shared<Texture2D> m_AtlasTexture;
	};

}