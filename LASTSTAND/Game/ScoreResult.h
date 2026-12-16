#pragma once
#include <string>

// スコアの項目の種類（種類ごとに、日本語の文字の画像が決まっている）
enum EnScoreItem
{
    enScoreItem_Enemy,       // 敵撃破
    enScoreItem_Boss,        // ボス撃破
    enScoreItem_TimeBonus,   // 時間ボーナス
    enScoreItem_Other        // その他（文字は英語）
};

// クリア後のスコア画面。項目を順番に出して、合計、クリア時間、ハイスコア、ランクを出す
class ScoreResult : public IGameObject
{
public:
    ~ScoreResult();

    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;

    // 項目を足す（NewGOのすぐあとに、出したい順で呼ぶ）
    void AddItem(EnScoreItem kind, int points);

    // 合計
    void SetTotal(int total)
    {
        m_total = total;
    }

    // クリアにかかった時間（秒）
    void SetClearTime(int seconds)
    {
        m_clearSecond = seconds;
    }

    // タイトルに戻る要求
    bool IsFinished() const
    {
        return m_isFinished;
    }

private:
    static const int MAX_ITEMS = 6;
    static const int MAX_ROWS = MAX_ITEMS + 3;   // 項目、合計、クリア時間、ハイスコア

    EnScoreItem  m_kinds[MAX_ITEMS] = {};
    int          m_points[MAX_ITEMS] = {};
    int          m_itemCount = 0;
    int          m_total = 0;
    int          m_clearSecond = 0;

    int          m_rowCount = 0;
    int          m_rowLabel[MAX_ROWS] = {};      // 文字の画像の番号。-1は英語の文字
    float        m_rowY[MAX_ROWS] = {};
    float        m_rowStart[MAX_ROWS] = {};

    FontRender   m_valueFonts[MAX_ROWS];
    FontRender   m_otherFont;

    SpriteRender m_backRender;
    SpriteRender m_logoRender;
    SpriteRender m_plateRenders[MAX_ROWS];
    SpriteRender m_labelRenders[MAX_ROWS];
    SpriteRender m_rankLabelRender;
    SpriteRender m_rankRender;
    SpriteRender m_newRecordRender;
    SpriteRender m_buttonRender;

    float m_timer = 0.0f;
    float m_rankStart = 0.0f;
    float m_endTime = 0.0f;
    bool  m_isNewRecord = false;
    bool  m_isFinished = false;
};