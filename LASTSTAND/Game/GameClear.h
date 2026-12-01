#pragma once

class GameClear : public IGameObject
{
public:
    GameClear();
    ~GameClear();

    bool Start();
    void Update();
    void Render(RenderContext& rc);

    // タイトルに戻る要求を取得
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
    // クリア画面背景
    SpriteRender m_spriteRender;

    bool m_isRetry = false;

    // 最終スコア
    int m_score = 0;
    FontRender m_scoreFontRender;

    // 最終スコア背景
    SpriteRender m_scoreBackRender;
};

