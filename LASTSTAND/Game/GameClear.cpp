#include "stdafx.h"
#include "SceneSound.h"
#include "GameClear.h"
#include "ScreenMotion.h"
#include <cmath>

namespace
{
    // 背景がゆっくり拡大・縮小する大きさ（0.04なら、最大4%大きくなる）
    constexpr float ZOOM_AMOUNT = 0.04f;
    constexpr float ZOOM_SPEED = 0.6f;

    // 位置（画面の中心が原点、上がプラス）
    constexpr float BANNER_Y = 280.0f;
    constexpr float BUTTON_Y = -380.0f;
    constexpr float BUTTON_SCALE = 0.6f;

    // 演出の時間（秒）
    constexpr float BANNER_DELAY = 0.3f;        // 文字が出始めるまで
    constexpr float BANNER_POP_TIME = 0.7f;     // 文字が大きく出て、縮んで止まる時間
    constexpr float BANNER_START_SCALE = 3.0f;
    constexpr float BUTTON_DELAY = 1.6f;        // 案内が出るまで
    constexpr float INPUT_READY_TIME = 1.2f;    // Aボタンを受け付けるまで

    float Clamp01(float value)
    {
        if (value < 0.0f) return 0.0f;
        if (value > 1.0f) return 1.0f;
        return value;
    }

    // 行きすぎてから戻る
    float EaseOutBack(float progress)
    {
        const float c1 = 1.70158f;
        const float c3 = c1 + 1.0f;
        const float p = progress - 1.0f;
        return 1.0f + c3 * p * p * p + c1 * p * p;
    }
}

GameClear::GameClear()
{
}

GameClear::~GameClear()
{
    DeleteGO(FindGO<ScreenParticles>("clearParticles"));
}

bool GameClear::Start()
{
    SceneSound::PlayBgm(SceneSound::enSound_ClearBgm, SceneSound::CLEAR_HOLD);

    m_spriteRender.Init("Assets/sprite/clear_bg.dds", 1920.0f, 1080.0f);
    m_bannerRender.Init("Assets/sprite/clear_banner.dds", 1080.0f, 364.0f);
    m_buttonRender.Init("Assets/sprite/button_result.dds", 1088.0f, 364.0f);
    m_timer = -SceneSound::CLEAR_HOLD;

    m_buttonRender.SetPosition(Vector3(0.0f, BUTTON_Y, 0.0f));
    m_buttonRender.SetScale(Vector3(BUTTON_SCALE, BUTTON_SCALE, 1.0f));

    // 紙吹雪と、暗い画面から見えてくる動き
    ScreenParticles* particles = NewGO<ScreenParticles>(5, "clearParticles");
    particles->SetType(enParticle_Confetti);

    ScreenFade* fade = NewGO<ScreenFade>(20);
    fade->Init(0.8f, SceneSound::CLEAR_HOLD);

    return true;
}

void GameClear::Update()
{
    m_timer += 1.0f / 60.0f;

    // 背景をゆっくり拡大・縮小する
    const float zoom = 1.0f + ZOOM_AMOUNT * 0.5f * (1.0f - cosf(m_timer * ZOOM_SPEED));
    m_spriteRender.SetScale(Vector3(zoom, zoom, 1.0f));
    m_spriteRender.Update();

    // GAME CLEAR の文字：大きく出て、縮んで止まる。そのあと、ゆっくり脈打つ
    const float popProgress = Clamp01((m_timer - BANNER_DELAY) / BANNER_POP_TIME);
    float bannerScale = BANNER_START_SCALE + (1.0f - BANNER_START_SCALE) * EaseOutBack(popProgress);
    if (popProgress >= 1.0f)
    {
        bannerScale = 1.0f + 0.02f * sinf(m_timer * 3.0f);
    }
    m_bannerRender.SetPosition(Vector3(0.0f, BANNER_Y, 0.0f));
    m_bannerRender.SetScale(Vector3(bannerScale, bannerScale, 1.0f));
    m_bannerRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, popProgress));
    m_bannerRender.Update();

    // Aボタンの案内：出たあと、点滅する
    float buttonAlpha = 0.0f;
    if (m_timer >= BUTTON_DELAY)
    {
        buttonAlpha = 0.6f + 0.4f * sinf((m_timer - BUTTON_DELAY) * 4.0f);
    }
    m_buttonRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, buttonAlpha));
    m_buttonRender.Update();

    // Aボタンでスコア画面へ（Game側で切り替える）
    if (m_timer >= INPUT_READY_TIME && g_pad[0]->IsTrigger(enButtonA) && !m_isRetry)
    {
        SceneSound::PlayEffect(SceneSound::enSound_Decide);
        m_isRetry = true;
    }
}

void GameClear::Render(RenderContext& rc)
{
    m_spriteRender.Draw(rc);
    m_bannerRender.Draw(rc);

    if (m_timer >= BUTTON_DELAY)
    {
        m_buttonRender.Draw(rc);
    }
}