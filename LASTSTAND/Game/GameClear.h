#pragma once

class GameClear : public IGameObject
{
public:
    GameClear();
    ~GameClear();

    bool Start();
    void Update();
    void Render(RenderContext& rc);

    // スコア画面へ進む要求を取得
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
    SpriteRender m_bannerRender;   // GAME CLEAR の文字
    SpriteRender m_buttonRender;   // Aボタンの案内

    bool  m_isRetry = false;
    int   m_score = 0;
    float m_timer = 0.0f;
};