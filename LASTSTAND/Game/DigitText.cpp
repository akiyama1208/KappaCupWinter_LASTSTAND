#include "stdafx.h"
#include "DigitText.h"
#include "HudLayout.h"

namespace
{
    constexpr float GLYPH_HEIGHT = 96.0f;
    constexpr float SPACE_WIDTH = 28.0f;    // 空白の幅
    constexpr float GLYPH_GAP = 0.0f;       // 文字と文字の間

    struct GlyphInfo
    {
        char        ch;
        const char* path;
        float       width;
    };

    // 並びは、DigitText.h の GLYPH_COUNT と同じ
    const GlyphInfo GLYPHS[] =
    {
        { '0', "Assets/sprite/digit_0.dds",     68.0f },
        { '1', "Assets/sprite/digit_1.dds",     56.0f },
        { '2', "Assets/sprite/digit_2.dds",     68.0f },
        { '3', "Assets/sprite/digit_3.dds",     68.0f },
        { '4', "Assets/sprite/digit_4.dds",     72.0f },
        { '5', "Assets/sprite/digit_5.dds",     68.0f },
        { '6', "Assets/sprite/digit_6.dds",     68.0f },
        { '7', "Assets/sprite/digit_7.dds",     68.0f },
        { '8', "Assets/sprite/digit_8.dds",     68.0f },
        { '9', "Assets/sprite/digit_9.dds",     68.0f },
        { ':', "Assets/sprite/digit_colon.dds", 32.0f },
        { '/', "Assets/sprite/digit_slash.dds", 68.0f },
        { '+', "Assets/sprite/digit_plus.dds",  68.0f },
    };

    int FindGlyph(char ch)
    {
        for (int i = 0; i < 13; i++)
        {
            if (GLYPHS[i].ch == ch)
            {
                return i;
            }
        }
        return -1;
    }
}

DigitText::~DigitText()
{
    for (int i = 0; i < MAX_CHARS; i++)
    {
        for (int g = 0; g < GLYPH_COUNT; g++)
        {
            delete m_sprites[i][g];
            m_sprites[i][g] = nullptr;
        }
    }
}

void DigitText::SetText(const char* text)
{
    if (m_text == text)
    {
        return;
    }
    m_text = text;

    m_count = 0;
    for (int i = 0; text[i] != '\0' && m_count < MAX_CHARS; i++)
    {
        const int glyph = FindGlyph(text[i]);
        m_glyphs[m_count] = glyph;

        // 初めて使う文字は、ここで読み込む
        if (glyph >= 0 && m_sprites[m_count][glyph] == nullptr)
        {
            WarnIfMissing(GLYPHS[glyph].path);
            SpriteRender* sprite = new SpriteRender();
            sprite->Init(GLYPHS[glyph].path, GLYPHS[glyph].width, GLYPH_HEIGHT);
            m_sprites[m_count][glyph] = sprite;
        }
        m_count++;
    }
}

float DigitText::GetWidth() const
{
    float width = 0.0f;
    for (int i = 0; i < m_count; i++)
    {
        const float w = (m_glyphs[i] >= 0) ? GLYPHS[m_glyphs[i]].width : SPACE_WIDTH;
        width += (w + GLYPH_GAP) * m_scale;
    }
    return width;
}

void DigitText::Draw(RenderContext& rc)
{
    float x = m_position.x;

    for (int i = 0; i < m_count; i++)
    {
        const int glyph = m_glyphs[i];
        const float w = (glyph >= 0) ? GLYPHS[glyph].width : SPACE_WIDTH;

        if (glyph >= 0)
        {
            SpriteRender* sprite = m_sprites[i][glyph];
            sprite->SetPosition(Vector3(x + w * m_scale * 0.5f, m_position.y, 0.0f));
            sprite->SetScale(Vector3(m_scale, m_scale, 1.0f));
            sprite->SetMulColor(m_color);
            sprite->Update();
            sprite->Draw(rc);
        }

        x += (w + GLYPH_GAP) * m_scale;
    }
}