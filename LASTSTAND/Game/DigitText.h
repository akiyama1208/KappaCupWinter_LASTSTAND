#pragma once
#include <string>

// 金色の数字の画像で、数字を出す（0〜9、:、/、+、空白が使える）
// 数字の画像は Assets/sprite/digit_*.dds
class DigitText
{
public:
    ~DigitText();

    // 大きさ（1.0で高さ96）
    void SetScale(float scale)
    {
        m_scale = scale;
    }

    // 位置（文字の左端と、縦の中心）
    void SetPosition(const Vector3& position)
    {
        m_position = position;
    }

    // 色（白で、元の金色）
    void SetColor(const Vector4& color)
    {
        m_color = color;
    }

    // 文字を決める。画像は、必要になったときに読み込むので、UpdateのなかでSetTextを呼ぶこと
    void SetText(const char* text);

    // 並べたときの幅
    float GetWidth() const;

    void Draw(RenderContext& rc);

private:
    static const int MAX_CHARS = 12;
    static const int GLYPH_COUNT = 13;

    SpriteRender* m_sprites[MAX_CHARS][GLYPH_COUNT] = {};   // 文字の位置ごと、種類ごとの画像
    int           m_glyphs[MAX_CHARS] = {};                 // 各位置の種類。-1は空白
    int           m_count = 0;
    std::string   m_text;
    float         m_scale = 0.5f;
    Vector3       m_position = Vector3::Zero;
    Vector4       m_color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
};
