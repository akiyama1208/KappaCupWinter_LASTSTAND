#include "stdafx.h"
#include "HudLayout.h"
#include "TimeLimit.h"
#include <cstdio>

namespace
{
    // 制限時間（秒）。仮の値。プレイ時間の平均が分かったら調整する
    constexpr float TIME_LIMIT = 180.0f;

    // 残り時間がこの値以下になったら、表示を赤くする（秒）
    constexpr float TIME_WARNING = 30.0f;

}

bool TimeLimit::Start()
{
    m_remainTime = TIME_LIMIT;
    m_limitTime = TIME_LIMIT;
    m_isRunning = true;

    WarnIfMissing("Assets/sprite/hud_time.dds");
    m_labelRender.Init("Assets/sprite/hud_time.dds", 176.0f, HudLayout::HP_LABEL_HEIGHT);
    m_labelRender.SetPivot(Vector2(0.0f, 0.5f));
    m_labelRender.SetPosition(Vector3(HudLayout::TIME_LABEL_X, HudLayout::TIME_Y, 0.0f));
    m_labelRender.Update();

    m_digits.SetScale(HudLayout::TIME_DIGIT_SCALE);
    m_digits.SetPosition(Vector3(HudLayout::TIME_DIGIT_X, HudLayout::TIME_Y, 0.0f));
    m_digits.SetText("00:00");

    return true;
}

void TimeLimit::Update()
{
    if (m_isRunning)
    {
        m_remainTime -= 1.0f / 60.0f;
        if (m_remainTime < 0.0f)
        {
            m_remainTime = 0.0f;
        }
    }

    // 表示は切り上げる（0:00になるのは時間切れの瞬間だけ）
    int remainSec = static_cast<int>(m_remainTime + 0.99f);

    char text[32];
    sprintf_s(text, 32, "%02d:%02d", remainSec / 60, remainSec % 60);
    m_digits.SetText(text);

    if (m_remainTime <= TIME_WARNING)
    {
        m_digits.SetColor(Vector4(1.0f, 0.35f, 0.3f, 1.0f));
    }
    else
    {
        m_digits.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

void TimeLimit::Render(RenderContext& rc)
{
    m_labelRender.Draw(rc);
    m_digits.Draw(rc);
}