#pragma once
#include "DigitText.h"

// 制限時間を管理して、画面に残り時間を表示する
class TimeLimit : public IGameObject
{
public:
    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;

    // 時間切れになったか
    bool IsTimeUp() const
    {
        return m_remainTime <= 0.0f;
    }

    // 時間を止める（ゲームオーバー・クリアのとき）
    void Stop()
    {
        m_isRunning = false;
    }

    // 始まってから経った時間（秒）
    float GetElapsedTime() const
    {
        return m_limitTime - m_remainTime;
    }

    // 残り時間（秒）
    float GetRemainTime() const
    {
        return m_remainTime;
    }

private:
    SpriteRender m_labelRender;   // 「残り時間」の文字（画像）
    DigitText    m_digits;        // 数字（画像）
    float m_remainTime = 0.0f;
    float m_limitTime = 0.0f;
    bool  m_isRunning = true;
};
