#include "stdafx.h"
#include "TimeLimit.h"

namespace
{
    // 制限時間（秒）。仮の値。プレイ時間の平均が分かったら調整する
    constexpr float TIME_LIMIT = 180.0f;

    // 残り時間がこの値以下になったら、表示を赤くする（秒）
    constexpr float TIME_WARNING = 30.0f;

    // 表示位置
    constexpr float TIME_POS_X = -100.0f;
    constexpr float TIME_POS_Y = 480.0f;
}

bool TimeLimit::Start()
{
    m_remainTime = TIME_LIMIT;
    m_limitTime = TIME_LIMIT;
    m_isRunning = true;

    m_fontRender.SetPosition(Vector3(TIME_POS_X, TIME_POS_Y, 0.0f));
    m_fontRender.SetText(L"TIME 00:00");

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

    wchar_t text[32];
    swprintf_s(text, 32, L"TIME %02d:%02d", remainSec / 60, remainSec % 60);
    m_fontRender.SetText(text);

    if (m_remainTime <= TIME_WARNING)
    {
        m_fontRender.SetColor(Vector4(1.0f, 0.2f, 0.2f, 1.0f));
    }
    else
    {
        m_fontRender.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    }
}

void TimeLimit::Render(RenderContext& rc)
{
    m_fontRender.Draw(rc);
}