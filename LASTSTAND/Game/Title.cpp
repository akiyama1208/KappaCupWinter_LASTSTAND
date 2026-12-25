#include "stdafx.h"
#include "SceneSound.h"
#include "Title.h"
#include "Game.h"
#include "HowToPlay.h"
#include "ScreenMotion.h"
#include <cmath>

namespace
{
    // 位置（画面の中心が原点、上がプラス）
    constexpr float LOGO_X = 420.0f;
    constexpr float LOGO_Y = 330.0f;
    constexpr float LOGO_START_Y = 800.0f;     // ロゴが落ちてくる前の高さ
    constexpr float MENU_X = 420.0f;
    constexpr float MENU_FIRST_Y = -90.0f;
    constexpr float MENU_STEP = -150.0f;
    constexpr float BUTTON_SCALE = 0.75f;
    constexpr float BUTTON_HALF_WIDTH = 450.0f;   // ボタン画像の幅の半分
    constexpr float CURSOR_SCALE = 0.6f;
    constexpr float HINT_Y = -470.0f;

    // 演出の時間（秒）
    constexpr float LOGO_DROP_TIME = 0.9f;
    constexpr float MENU_DELAY = 1.0f;         // 最初のボタンが出るまで
    constexpr float MENU_INTERVAL = 0.2f;      // ボタンとボタンの間隔
    constexpr float MENU_SLIDE_TIME = 0.4f;
    constexpr float MENU_SLIDE_DISTANCE = 700.0f;
    constexpr float INPUT_READY_TIME = 1.8f;   // ボタンを受け付け始める時間

    // 背景がゆっくり拡大・縮小する大きさ
    constexpr float ZOOM_AMOUNT = 0.03f;
    constexpr float ZOOM_SPEED = 0.5f;

    // 左スティックで上下に動かす、倒す深さ
    constexpr float STICK_THRESHOLD = 0.6f;

    float Clamp01(float value)
    {
        if (value < 0.0f) return 0.0f;
        if (value > 1.0f) return 1.0f;
        return value;
    }

    float EaseOut(float progress)
    {
        return 1.0f - (1.0f - progress) * (1.0f - progress);
    }

    // 行きすぎてから戻る（ロゴが落ちて、はずむ）
    float EaseOutBack(float progress)
    {
        const float c1 = 1.70158f;
        const float c3 = c1 + 1.0f;
        const float p = progress - 1.0f;
        return 1.0f + c3 * p * p * p + c1 * p * p;
    }
}

Title::Title()
{
}

Title::~Title()
{
    // タイトルBGM削除
    DeleteGO(titleBGM);

    DeleteGO(FindGO<ScreenParticles>("titleParticles"));
}

bool Title::Start()
{
    // タイトルBGM（遊び方説明から戻ってきたときは、続けて流れるので、待たない）
    const bool isBgmContinue = SceneSound::IsBgm(SceneSound::enSound_TitleBgm);
    const float hold = isBgmContinue ? 0.0f : SceneSound::TITLE_HOLD;
    SceneSound::PlayBgm(SceneSound::enSound_TitleBgm, hold);
    m_timer = -hold;

    m_bgRender.Init("Assets/sprite/title_bg.dds", 1920.0f, 1080.0f);
    m_logoRender.Init("Assets/sprite/title_logo.dds", 1024.0f, 384.0f);
    m_buttonRenders[enMenu_Start].Init("Assets/sprite/menu_start.dds", 900.0f, 170.0f);
    m_buttonRenders[enMenu_HowToPlay].Init("Assets/sprite/menu_howto.dds", 900.0f, 170.0f);
    m_cursorRender.Init("Assets/sprite/menu_cursor.dds", 128.0f, 128.0f);
    m_hintRender.Init("Assets/sprite/menu_hint.dds", 1000.0f, 96.0f);

    m_hintRender.SetPosition(Vector3(0.0f, HINT_Y, 0.0f));
    m_hintRender.SetScale(Vector3(0.8f, 0.8f, 1.0f));
    m_hintRender.Update();

    // ほこりが漂う動きと、暗い画面から見えてくる動き
    ScreenParticles* particles = NewGO<ScreenParticles>(5, "titleParticles");
    particles->SetType(enParticle_Dust);

    ScreenFade* fade = NewGO<ScreenFade>(20);
    fade->Init(0.8f, hold);

    return true;
}

void Title::Update()
{
    m_timer += 1.0f / 60.0f;

    // 背景をゆっくり拡大・縮小する
    const float zoom = 1.0f + ZOOM_AMOUNT * 0.5f * (1.0f - cosf(m_timer * ZOOM_SPEED));
    m_bgRender.SetScale(Vector3(zoom, zoom, 1.0f));
    m_bgRender.Update();

    // ロゴが上から落ちてきて、はずんで止まる。そのあと、ゆっくり脈打つ
    const float dropProgress = Clamp01(m_timer / LOGO_DROP_TIME);
    const float logoY = LOGO_Y + (LOGO_START_Y - LOGO_Y) * (1.0f - EaseOutBack(dropProgress));
    const float logoScale = (dropProgress >= 1.0f) ? 1.0f + 0.015f * sinf(m_timer * 2.0f) : 1.0f;
    m_logoRender.SetPosition(Vector3(LOGO_X, logoY, 0.0f));
    m_logoRender.SetScale(Vector3(logoScale, logoScale, 1.0f));
    m_logoRender.Update();

    // メニューのボタンが、右から滑り込む。選んでいるボタンは、大きく明るく、脈打つ
    for (int i = 0; i < enMenu_Num; i++)
    {
        const float start = MENU_DELAY + MENU_INTERVAL * i;
        const float progress = Clamp01((m_timer - start) / MENU_SLIDE_TIME);
        const float x = MENU_X + MENU_SLIDE_DISTANCE * (1.0f - EaseOut(progress));
        const float y = MENU_FIRST_Y + MENU_STEP * i;

        float scale = BUTTON_SCALE;
        Vector4 color(0.55f, 0.55f, 0.55f, 0.85f * progress);
        if (i == m_selected)
        {
            scale = BUTTON_SCALE * (1.06f + 0.02f * sinf(m_timer * 6.0f));
            color = Vector4(1.0f, 1.0f, 1.0f, progress);
        }

        m_buttonRenders[i].SetPosition(Vector3(x, y, 0.0f));
        m_buttonRenders[i].SetScale(Vector3(scale, scale, 1.0f));
        m_buttonRenders[i].SetMulColor(color);
        m_buttonRenders[i].Update();
    }

    // カーソルが、選んでいるボタンの左で、左右に動く
    const float cursorX = MENU_X - BUTTON_HALF_WIDTH * BUTTON_SCALE - 50.0f + 8.0f * sinf(m_timer * 8.0f);
    const float cursorY = MENU_FIRST_Y + MENU_STEP * m_selected;
    const float cursorAlpha = Clamp01((m_timer - MENU_DELAY - MENU_INTERVAL) / MENU_SLIDE_TIME);
    m_cursorRender.SetPosition(Vector3(cursorX, cursorY, 0.0f));
    m_cursorRender.SetScale(Vector3(CURSOR_SCALE, CURSOR_SCALE, 1.0f));
    m_cursorRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, cursorAlpha));
    m_cursorRender.Update();

    // ボタンが出そろうまでは、操作を受け付けない
    if (m_timer < INPUT_READY_TIME)
    {
        return;
    }

    // 十字キーか、左スティック（WASDも）の上下で、選ぶ
    const float stickY = g_pad[0]->GetLStickYF();
    const bool isUp = g_pad[0]->IsTrigger(enButtonUp) ||
        (stickY > STICK_THRESHOLD && m_prevStickY <= STICK_THRESHOLD);
    const bool isDown = g_pad[0]->IsTrigger(enButtonDown) ||
        (stickY < -STICK_THRESHOLD && m_prevStickY >= -STICK_THRESHOLD);
    m_prevStickY = stickY;

    if (isUp)
    {
        m_selected = (m_selected + enMenu_Num - 1) % enMenu_Num;
        SceneSound::PlayEffect(SceneSound::enSound_Select);
    }
    if (isDown)
    {
        m_selected = (m_selected + 1) % enMenu_Num;
        SceneSound::PlayEffect(SceneSound::enSound_Select);
    }

    // Aボタンで決定
    if (g_pad[0]->IsTrigger(enButtonA))
    {
        SceneSound::PlayEffect(SceneSound::enSound_Decide);

        if (m_selected == enMenu_Start)
        {
            // ゲームの最初の1フレームより先に、画面を黒くしておく（前のゲームの画面が一瞬見えるのを隠す）
            ScreenFade* fade = NewGO<ScreenFade>(20);
            fade->Init(0.5f, 0.3f);

            NewGO<Game>(0, "game");
        }
        else
        {
            NewGO<HowToPlay>(0, "howToPlay");
        }
        DeleteGO(this);
        return;
    }
}

void Title::Render(RenderContext& rc)
{
    m_bgRender.Draw(rc);
    m_logoRender.Draw(rc);

    for (int i = 0; i < enMenu_Num; i++)
    {
        m_buttonRenders[i].Draw(rc);
    }

    m_cursorRender.Draw(rc);

    if (m_timer >= INPUT_READY_TIME)
    {
        m_hintRender.Draw(rc);
    }
}