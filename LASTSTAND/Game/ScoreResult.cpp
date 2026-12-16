#include "stdafx.h"
#include "SceneSound.h"
#include "ScoreResult.h"
#include "HudLayout.h"
#include "ScreenMotion.h"
#include <cstdio>
#include <cmath>

namespace
{
    // 画面が出てから、ボタンを受け付けるまでの時間（クリア画面のAボタンで飛ばさないため）
    constexpr float INPUT_LOCK_TIME = 0.5f;

    // 演出の時間（秒）
    constexpr float FIRST_DELAY = 0.8f;       // 最初の項目が出るまで
    constexpr float ITEM_INTERVAL = 1.0f;     // 項目と項目の間隔
    constexpr float SLIDE_TIME = 0.3f;        // 滑り込む時間
    constexpr float SLIDE_DISTANCE = 300.0f;  // 滑り込む距離
    constexpr float COUNT_DELAY = 0.2f;       // 出てから数え始めるまで
    constexpr float COUNT_TIME = 0.7f;        // 点が数え上がる時間
    constexpr float TOTAL_COUNT_TIME = 1.0f;  // 合計が数え上がる時間
    constexpr float TIME_ROW_DELAY = 1.2f;    // 合計から、クリア時間が出るまで
    constexpr float HIGH_ROW_DELAY = 0.6f;    // クリア時間から、ハイスコアが出るまで
    constexpr float RANK_DELAY = 0.8f;        // ハイスコアから、ランクが出るまで
    constexpr float RANK_POP_TIME = 0.25f;    // ランクが出る時間
    constexpr float END_DELAY = 0.8f;         // ランクが出てから、ボタンを受け付けるまで
    constexpr float LOGO_DROP_TIME = 0.5f;    // ロゴが降りてくる時間
    constexpr float LOGO_DROP_HEIGHT = 200.0f;

    // 画像の大きさ（DDSの大きさと同じにする）
    constexpr float PLATE_IMAGE_W = 1600.0f;
    constexpr float PLATE_IMAGE_H = 152.0f;
    constexpr float LOGO_IMAGE_W = 1200.0f;
    constexpr float LOGO_IMAGE_H = 396.0f;
    constexpr float NEWREC_IMAGE_W = 1188.0f;
    constexpr float NEWREC_IMAGE_H = 236.0f;
    constexpr float LABEL_IMAGE_H = 68.0f;

    // 項目の文字の画像（番号は、この並び順）
    enum
    {
        LABEL_ENEMY,
        LABEL_BOSS,
        LABEL_TIMEBONUS,
        LABEL_TOTAL,
        LABEL_CLEARTIME,
        LABEL_HIGHSCORE,
        LABEL_RANK,
        LABEL_COUNT
    };

    struct LabelInfo
    {
        const char* path;
        float       width;
    };

    const LabelInfo LABELS[LABEL_COUNT] =
    {
        { "Assets/sprite/label_enemy.dds",     172.0f },
        { "Assets/sprite/label_boss.dds",      228.0f },
        { "Assets/sprite/label_timebonus.dds", 332.0f },
        { "Assets/sprite/label_total.dds",     116.0f },
        { "Assets/sprite/label_cleartime.dds", 276.0f },
        { "Assets/sprite/label_highscore.dds", 276.0f },
        { "Assets/sprite/label_rank.dds",      168.0f },
    };

    // 表示位置と大きさ
    constexpr float PLATE_X = -120.0f;         // 行の板の中心
    constexpr float PLATE_WIDTH = 920.0f;
    constexpr float LABEL_SCALE = 0.85f;
    constexpr float LABEL_LEFT_X = PLATE_X - PLATE_WIDTH * 0.5f + 110.0f;   // 文字の左端
    constexpr float VALUE_X = PLATE_X + 40.0f;                              // 数字の左端
    constexpr float FIRST_Y = 290.0f;
    constexpr float TOTAL_GAP = -25.0f;        // 最後の項目と合計の間の空き
    constexpr float TEXT_CENTER_OFFSET = HudLayout::FONT_CENTER_DROP;   // FontRenderの位置は文字の上。中心より、これだけ上に指定する
    constexpr float LOGO_X = 0.0f;
    constexpr float LOGO_Y = 450.0f;
    constexpr float LOGO_SCALE = 0.42f;
    constexpr float RANK_X = 640.0f;
    constexpr float RANK_LABEL_Y = 340.0f;
    constexpr float RANK_Y = 100.0f;
    constexpr float RANK_SCALE_START = 1.6f;
    constexpr float RANK_SCALE_END = 0.8f;
    constexpr float NEWREC_Y = -190.0f;
    constexpr float NEWREC_SCALE = 0.45f;
    constexpr float BUTTON_Y = -450.0f;
    constexpr float BUTTON_SCALE = 0.4f;

    // ランクの基準（合計点）
    constexpr int RANK_S_SCORE = 30000;
    constexpr int RANK_A_SCORE = 25000;
    constexpr int RANK_B_SCORE = 20000;

    // ハイスコアを保存するファイル（ゲームを実行する場所に作られる）
    const char* HIGH_SCORE_FILE = "highscore.dat";

    float Clamp01(float value)
    {
        if (value < 0.0f) return 0.0f;
        if (value > 1.0f) return 1.0f;
        return value;
    }

    // 開始時間から、決めた時間で、0から1へ進む
    float Progress(float time, float start, float duration)
    {
        return Clamp01((time - start) / duration);
    }

    // 最初は速く、最後はゆっくり
    float EaseOut(float progress)
    {
        return 1.0f - (1.0f - progress) * (1.0f - progress);
    }

    int LoadHighScore()
    {
        int score = 0;
        FILE* file = nullptr;
        if (fopen_s(&file, HIGH_SCORE_FILE, "rb") == 0 && file != nullptr)
        {
            if (fread(&score, sizeof(int), 1, file) != 1)
            {
                score = 0;
            }
            fclose(file);
        }
        return score;
    }

    void SaveHighScore(int score)
    {
        FILE* file = nullptr;
        if (fopen_s(&file, HIGH_SCORE_FILE, "wb") == 0 && file != nullptr)
        {
            fwrite(&score, sizeof(int), 1, file);
            fclose(file);
        }
    }
}

ScoreResult::~ScoreResult()
{
    DeleteGO(FindGO<ScreenParticles>("resultParticles"));
}

void ScoreResult::AddItem(EnScoreItem kind, int points)
{
    if (m_itemCount >= MAX_ITEMS)
    {
        return;
    }

    m_kinds[m_itemCount] = kind;
    m_points[m_itemCount] = points;
    m_itemCount++;
}

bool ScoreResult::Start()
{
    SceneSound::PlayBgm(SceneSound::enSound_ResultBgm, SceneSound::RESULT_HOLD);
    m_timer = -SceneSound::RESULT_HOLD;

    // 背景とロゴ
    m_backRender.Init("Assets/sprite/result_bg.dds", 1920.0f, 1080.0f);
    m_backRender.Update();

    m_logoRender.Init("Assets/sprite/result_logo.dds", LOGO_IMAGE_W, LOGO_IMAGE_H);
    m_logoRender.SetScale(Vector3(LOGO_SCALE, LOGO_SCALE, 1.0f));

    // 行の数と位置。項目 → 合計 → クリア時間 → ハイスコア の順
    const float step = (m_itemCount <= 4) ? -100.0f : -85.0f;
    const float plateScale = PLATE_WIDTH / PLATE_IMAGE_W;
    m_rowCount = m_itemCount + 3;

    const int totalRow = m_itemCount;
    const int timeRow = m_itemCount + 1;
    const int highRow = m_itemCount + 2;

    for (int r = 0; r < m_rowCount; r++)
    {
        if (r < m_itemCount)
        {
            m_rowY[r] = FIRST_Y + step * r;
            m_rowStart[r] = FIRST_DELAY + ITEM_INTERVAL * r;
        }
        else if (r == totalRow)
        {
            m_rowY[r] = FIRST_Y + step * m_itemCount + TOTAL_GAP;
            m_rowStart[r] = FIRST_DELAY + ITEM_INTERVAL * m_itemCount;
        }
        else
        {
            m_rowY[r] = m_rowY[r - 1] + step;
            m_rowStart[r] = m_rowStart[r - 1] +
                ((r == timeRow) ? TIME_ROW_DELAY : HIGH_ROW_DELAY);
        }

        // 文字の画像を決める
        int label = -1;
        if (r < m_itemCount)
        {
            switch (m_kinds[r])
            {
            case enScoreItem_Enemy:     label = LABEL_ENEMY;     break;
            case enScoreItem_Boss:      label = LABEL_BOSS;      break;
            case enScoreItem_TimeBonus: label = LABEL_TIMEBONUS; break;
            default:                    label = -1;              break;
            }
        }
        else if (r == totalRow)
        {
            label = LABEL_TOTAL;
        }
        else if (r == timeRow)
        {
            label = LABEL_CLEARTIME;
        }
        else
        {
            label = LABEL_HIGHSCORE;
        }
        m_rowLabel[r] = label;

        m_plateRenders[r].Init("Assets/sprite/result_plate.dds", PLATE_IMAGE_W, PLATE_IMAGE_H);
        m_plateRenders[r].SetScale(Vector3(plateScale, plateScale, 1.0f));

        if (label >= 0)
        {
            m_labelRenders[r].Init(LABELS[label].path, LABELS[label].width, LABEL_IMAGE_H);
            m_labelRenders[r].SetScale(Vector3(LABEL_SCALE, LABEL_SCALE, 1.0f));
        }
        else if (r < m_itemCount)
        {
            m_otherFont.SetText(L"OTHER");
        }
    }

    // クリア時間
    wchar_t timeText[32];
    swprintf_s(timeText, 32, L"%02d:%02d", m_clearSecond / 60, m_clearSecond % 60);
    m_valueFonts[timeRow].SetText(timeText);

    // ハイスコア（今回が最高なら、保存する）
    const int oldBest = LoadHighScore();
    m_isNewRecord = (m_total > oldBest);
    const int best = m_isNewRecord ? m_total : oldBest;
    if (m_isNewRecord)
    {
        SaveHighScore(m_total);
    }
    wchar_t highText[32];
    swprintf_s(highText, 32, L"%06d", best);
    m_valueFonts[highRow].SetText(highText);

    // ランクのメダル
    const char* rankPath = "Assets/sprite/rank_C.dds";
    if (m_total >= RANK_S_SCORE)
    {
        rankPath = "Assets/sprite/rank_S.dds";
    }
    else if (m_total >= RANK_A_SCORE)
    {
        rankPath = "Assets/sprite/rank_A.dds";
    }
    else if (m_total >= RANK_B_SCORE)
    {
        rankPath = "Assets/sprite/rank_B.dds";
    }
    m_rankRender.Init(rankPath, 512.0f, 512.0f);
    m_rankRender.SetPosition(Vector3(RANK_X, RANK_Y, 0.0f));

    m_rankLabelRender.Init(LABELS[LABEL_RANK].path, LABELS[LABEL_RANK].width, LABEL_IMAGE_H);
    m_rankLabelRender.SetPosition(Vector3(RANK_X, RANK_LABEL_Y, 0.0f));
    m_rankLabelRender.SetScale(Vector3(LABEL_SCALE, LABEL_SCALE, 1.0f));
    m_rankLabelRender.Update();

    // ハイスコア更新の文字と、Aボタンの案内
    m_newRecordRender.Init("Assets/sprite/result_newrecord.dds", NEWREC_IMAGE_W, NEWREC_IMAGE_H);
    m_newRecordRender.SetPosition(Vector3(RANK_X, NEWREC_Y, 0.0f));
    m_newRecordRender.SetScale(Vector3(NEWREC_SCALE, NEWREC_SCALE, 1.0f));

    m_buttonRender.Init("Assets/sprite/button_title.dds", 1088.0f, 364.0f);
    m_buttonRender.SetPosition(Vector3(0.0f, BUTTON_Y, 0.0f));
    m_buttonRender.SetScale(Vector3(BUTTON_SCALE, BUTTON_SCALE, 1.0f));
    m_buttonRender.Update();

    // ほこりが漂う動きと、暗い画面から見えてくる動き
    ScreenParticles* particles = NewGO<ScreenParticles>(11, "resultParticles");
    particles->SetType(enParticle_Dust);

    ScreenFade* fade = NewGO<ScreenFade>(20);
    fade->Init(0.6f, SceneSound::RESULT_HOLD);

    m_rankStart = m_rowStart[highRow] + RANK_DELAY;
    m_endTime = m_rankStart + RANK_POP_TIME + END_DELAY;

    return true;
}

void ScoreResult::Update()
{
    m_timer += 1.0f / 60.0f;

    // Aボタン：途中なら全部すぐに出す。全部出ていたら、終わる
    if (m_timer >= INPUT_LOCK_TIME && g_pad[0]->IsTrigger(enButtonA))
    {
        if (m_timer < m_endTime)
        {
            m_timer = m_endTime;
        }
        else
        {
            if (!m_isFinished)
            {
                SceneSound::PlayEffect(SceneSound::enSound_Decide);
            }
            m_isFinished = true;
        }
    }

    // ロゴ：上から降りてくる
    const float logoProgress = EaseOut(Progress(m_timer, 0.0f, LOGO_DROP_TIME));
    m_logoRender.SetPosition(Vector3(LOGO_X, LOGO_Y + LOGO_DROP_HEIGHT * (1.0f - logoProgress), 0.0f));
    m_logoRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, logoProgress));
    m_logoRender.Update();

    const int totalRow = m_itemCount;
    const float labelHalfScale = 0.5f * LABEL_SCALE;

    for (int r = 0; r < m_rowCount; r++)
    {
        const float start = m_rowStart[r];
        const float slide = EaseOut(Progress(m_timer, start, SLIDE_TIME));
        const float offsetX = -SLIDE_DISTANCE * (1.0f - slide);
        const Vector4 white(1.0f, 1.0f, 1.0f, slide);
        const Vector4 gold(1.0f, 0.88f, 0.3f, slide);

        m_plateRenders[r].SetPosition(Vector3(PLATE_X + offsetX, m_rowY[r], 0.0f));
        m_plateRenders[r].SetMulColor(white);
        m_plateRenders[r].Update();

        if (m_rowLabel[r] >= 0)
        {
            const float centerX = LABEL_LEFT_X + LABELS[m_rowLabel[r]].width * labelHalfScale;
            m_labelRenders[r].SetPosition(Vector3(centerX + offsetX, m_rowY[r], 0.0f));
            m_labelRenders[r].SetMulColor(white);
            m_labelRenders[r].Update();
        }
        else if (r < m_itemCount)
        {
            m_otherFont.SetPosition(Vector3(LABEL_LEFT_X + offsetX, m_rowY[r] + TEXT_CENTER_OFFSET, 0.0f));
            m_otherFont.SetColor(white);
        }

        m_valueFonts[r].SetPosition(Vector3(VALUE_X + offsetX, m_rowY[r] + TEXT_CENTER_OFFSET, 0.0f));
        m_valueFonts[r].SetColor(gold);

        // 点は、0から数え上がる
        if (r < m_itemCount)
        {
            const float count = Progress(m_timer, start + COUNT_DELAY, COUNT_TIME);
            wchar_t text[32];
            swprintf_s(text, 32, L"+ %d", static_cast<int>(m_points[r] * count));
            m_valueFonts[r].SetText(text);
        }
        else if (r == totalRow)
        {
            const float count = Progress(m_timer, start + COUNT_DELAY, TOTAL_COUNT_TIME);
            wchar_t text[32];
            swprintf_s(text, 32, L"%06d", static_cast<int>(m_total * count));
            m_valueFonts[r].SetText(text);
        }
    }

    // ランク：大きく出て、縮んで止まる
    const float rankProgress = Progress(m_timer, m_rankStart, RANK_POP_TIME);
    const float rankScale = RANK_SCALE_START +
        (RANK_SCALE_END - RANK_SCALE_START) * EaseOut(rankProgress);
    m_rankRender.SetScale(Vector3(rankScale, rankScale, 1.0f));
    m_rankRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, rankProgress));
    m_rankRender.Update();

    // ハイスコア更新：ゆっくり大きさが変わる
    const float pulse = NEWREC_SCALE * (1.0f + 0.06f * sinf(m_timer * 8.0f));
    m_newRecordRender.SetScale(Vector3(pulse, pulse, 1.0f));
    m_newRecordRender.Update();

    // ボタンの案内：点滅
    m_buttonRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, 0.65f + 0.35f * sinf(m_timer * 4.0f)));
    m_buttonRender.Update();
}

void ScoreResult::Render(RenderContext& rc)
{
    m_backRender.Draw(rc);
    m_logoRender.Draw(rc);

    for (int r = 0; r < m_rowCount; r++)
    {
        if (m_timer >= m_rowStart[r])
        {
            m_plateRenders[r].Draw(rc);

            if (m_rowLabel[r] >= 0)
            {
                m_labelRenders[r].Draw(rc);
            }
            else if (r < m_itemCount)
            {
                m_otherFont.Draw(rc);
            }

            m_valueFonts[r].Draw(rc);
        }
    }

    if (m_timer >= m_rankStart)
    {
        m_rankLabelRender.Draw(rc);
        m_rankRender.Draw(rc);

        if (m_isNewRecord && m_timer >= m_rankStart + RANK_POP_TIME)
        {
            m_newRecordRender.Draw(rc);
        }
    }

    if (m_timer >= m_endTime)
    {
        m_buttonRender.Draw(rc);
    }
}