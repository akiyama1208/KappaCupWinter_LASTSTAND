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
    SpriteRender m_spriteRender;
    bool m_isRetry = false;

    //スコア
    int m_score = 0;
    FontRender m_scoreFontRender;

    // スコア背景
    SpriteRender m_scoreBackRender;
};