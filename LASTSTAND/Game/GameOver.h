#pragma once

class GameOver : public IGameObject
{
public:
    GameOver();
    ~GameOver();

    bool Start();
    void Update();
    void Render(RenderContext& rc);

    // リトライ要求を取得
    bool IsRetry() const
    {
        return m_isRetry;
    }

    // スコア設定
    void SetScore(int score)
    {
        m_score = score;
    }

private:
    SpriteRender m_spriteRender;   // 背景
    SpriteRender m_bannerRender;   // GAME OVER の文字
    SpriteRender m_buttonRender;   // Aボタンの案内
    bool m_isRetry = false;

    //スコア
    int m_score = 0;
    FontRender m_scoreFontRender;

    // スコアの板と、「スコア」の文字（画像）
    SpriteRender m_scoreBackRender;
    SpriteRender m_scoreLabelRender;

    float m_timer = 0.0f;
};
