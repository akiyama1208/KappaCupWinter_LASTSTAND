#include "stdafx.h"
#include "SceneSound.h"
#include "HudLayout.h"
#include "GameOver.h"
#include "ScreenMotion.h"
#include <cmath>

namespace
{
    // 背景がゆっくり拡大・縮小する大きさ
    constexpr float ZOOM_AMOUNT = 0.04f;
    constexpr float ZOOM_SPEED = 0.6f;

    // 位置（画面の中心が原点、上がプラス）
    constexpr float BANNER_Y = 300.0f;
    constexpr float BANNER_START_Y = 900.0f;    // 文字が落ちてくる前の高さ
    constexpr float SCORE_Y = -60.0f;           // スコアの板の中心
    constexpr float SCORE_PLATE_WIDTH = 900.0f;
    constexpr float SCORE_LABEL_OFFSET_X = 90.0f;    // 板の左端から、「スコア」の左端まで
    constexpr float SCORE_LABEL_SCALE = 1.0f;
    constexpr float SCORE_VALUE_OFFSET_X = 420.0f;   // 板の左端から、数字の左端まで
    constexpr float SCORE_FONT_SCALE = 1.8f;
    constexpr float BUTTON_Y = -380.0f;
    constexpr float BUTTON_SCALE = 0.6f;

    // 演出の時間（秒）
    constexpr float BANNER_DELAY = 0.2f;        // 文字が落ち始めるまで
    constexpr float BANNER_DROP_TIME = 0.7f;    // 文字が落ちる時間
    constexpr float SHAKE_TIME = 0.5f;          // 落ちた瞬間の揺れの長さ
    constexpr float SHAKE_POWER = 18.0f;        // 揺れの大きさ
    constexpr float BUTTON_DELAY = 1.6f;        // 案内が出るまで
    constexpr float INPUT_READY_TIME = 1.0f;    // Aボタンを受け付けるまで

    float Clamp01(float value)
    {
        if (value < 0.0f) return 0.0f;
        if (value > 1.0f) return 1.0f;
        return value;
    }

    // 落ちて、ドンと止まる（少しはずむ）
    float EaseOutBounce(float progress)
    {
        const float n1 = 7.5625f;
        const float d1 = 2.75f;
        float x = progress;
        if (x < 1.0f / d1)
        {
            return n1 * x * x;
        }
        if (x < 2.0f / d1)
        {
            x -= 1.5f / d1;
            return n1 * x * x + 0.75f;
        }
        if (x < 2.5f / d1)
        {
            x -= 2.25f / d1;
            return n1 * x * x + 0.9375f;
        }
        x -= 2.625f / d1;
        return n1 * x * x + 0.984375f;
    }
}

GameOver::GameOver()
{
}

GameOver::~GameOver()
{
    DeleteGO(FindGO<ScreenParticles>("overParticles"));
}

bool GameOver::Start()
{
    SceneSound::PlayBgm(SceneSound::enSound_OverBgm, SceneSound::OVER_HOLD);

    m_spriteRender.Init(
        "Assets/sprite/over_bg.dds",
        1920.0f,
        1080.0f
    );

    m_bannerRender.Init("Assets/sprite/over_banner.dds", 1200.0f, 368.0f);
    m_buttonRender.Init("Assets/sprite/button_title.dds", 1088.0f, 364.0f);
    m_timer = -SceneSound::OVER_HOLD;

    m_buttonRender.SetPosition(Vector3(0.0f, BUTTON_Y, 0.0f));
    m_buttonRender.SetScale(Vector3(BUTTON_SCALE, BUTTON_SCALE, 1.0f));

    // スコアの板（結果画面と同じ板）
    constexpr float plateScale = SCORE_PLATE_WIDTH / 1600.0f;
    constexpr float plateLeft = -SCORE_PLATE_WIDTH * 0.5f;
    m_scoreBackRender.Init("Assets/sprite/result_plate.dds", 1600.0f, 152.0f);
    m_scoreBackRender.SetPosition(Vector3(0.0f, SCORE_Y, 0.0f));
    m_scoreBackRender.SetScale(Vector3(plateScale, plateScale, 1.0f));
    m_scoreBackRender.Update();

    // 「スコア」の文字（画像）
    m_scoreLabelRender.Init("Assets/sprite/label_score.dds", 188.0f, 68.0f);
    m_scoreLabelRender.SetPivot(Vector2(0.0f, 0.5f));
    m_scoreLabelRender.SetPosition(Vector3(plateLeft + SCORE_LABEL_OFFSET_X, SCORE_Y, 0.0f));
    m_scoreLabelRender.SetScale(Vector3(SCORE_LABEL_SCALE, SCORE_LABEL_SCALE, 1.0f));
    m_scoreLabelRender.Update();

    // スコアの数字（金色。FontRenderの位置は文字の上なので、板の中心より上に置く）
    m_scoreFontRender.SetPosition(
        Vector3(plateLeft + SCORE_VALUE_OFFSET_X, SCORE_Y + SCORE_FONT_SCALE * HudLayout::FONT_CENTER_DROP, 0.0f)
    );
    m_scoreFontRender.SetScale(SCORE_FONT_SCALE);
    m_scoreFontRender.SetColor(Vector4(1.0f, 0.88f, 0.3f, 1.0f));

    // 火の粉が昇る動きと、暗い画面から見えてくる動き
    ScreenParticles* particles = NewGO<ScreenParticles>(5, "overParticles");
    particles->SetType(enParticle_Ember);

    ScreenFade* fade = NewGO<ScreenFade>(20);
    fade->Init(0.8f, SceneSound::OVER_HOLD);

    return true;
}

void GameOver::Update()
{
    m_timer += 1.0f / 60.0f;

    // GAME OVER の文字：上から落ちて、ドンと止まる
    const float dropProgress = Clamp01((m_timer - BANNER_DELAY) / BANNER_DROP_TIME);
    const float bannerY = BANNER_START_Y + (BANNER_Y - BANNER_START_Y) * EaseOutBounce(dropProgress);

    // 落ちた瞬間に、画面を揺らす
    float shakeX = 0.0f;
    float shakeY = 0.0f;
    const float landTime = BANNER_DELAY + BANNER_DROP_TIME * 0.36f;   // 最初に地面に着く時間
    const float sinceLand = m_timer - landTime;
    if (sinceLand >= 0.0f && sinceLand < SHAKE_TIME)
    {
        const float power = SHAKE_POWER * (1.0f - sinceLand / SHAKE_TIME);
        shakeX = sinf(sinceLand * 60.0f) * power;
        shakeY = cosf(sinceLand * 47.0f) * power * 0.6f;
    }

    // 背景：ゆっくり拡大・縮小する
    const float zoom = 1.0f + ZOOM_AMOUNT * 0.5f * (1.0f - cosf(m_timer * ZOOM_SPEED));
    m_spriteRender.SetPosition(Vector3(shakeX, shakeY, 0.0f));
    m_spriteRender.SetScale(Vector3(zoom, zoom, 1.0f));
    m_spriteRender.Update();

    m_bannerRender.SetPosition(Vector3(shakeX, bannerY + shakeY, 0.0f));
    m_bannerRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, Clamp01(dropProgress * 4.0f)));
    m_bannerRender.Update();

    // Aボタンの案内：出たあと、点滅する
    float buttonAlpha = 0.0f;
    if (m_timer >= BUTTON_DELAY)
    {
        buttonAlpha = 0.6f + 0.4f * sinf((m_timer - BUTTON_DELAY) * 4.0f);
    }
    m_buttonRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, buttonAlpha));
    m_buttonRender.Update();

    // 最終スコア
    wchar_t scoreText[64];

    swprintf_s(
        scoreText,
        64,
        L"%06d",
        m_score
    );

    m_scoreFontRender.SetText(scoreText);

    // Aボタンでリトライ
    if (m_timer >= INPUT_READY_TIME && g_pad[0]->IsTrigger(enButtonA) && !m_isRetry)
    {
        SceneSound::PlayEffect(SceneSound::enSound_Decide);
        m_isRetry = true;
    }
}

void GameOver::Render(RenderContext& rc)
{
    m_spriteRender.Draw(rc);
    m_bannerRender.Draw(rc);

    // スコアの板、文字、数字
    m_scoreBackRender.Draw(rc);
    m_scoreLabelRender.Draw(rc);
    m_scoreFontRender.Draw(rc);

    if (m_timer >= BUTTON_DELAY)
    {
        m_buttonRender.Draw(rc);
    }
}