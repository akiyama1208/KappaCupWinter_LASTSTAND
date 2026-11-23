#include "stdafx.h"
#include "GameClear.h"

GameClear::GameClear()
{
}

GameClear::~GameClear()
{
}

bool GameClear::Start()
{
    m_spriteRender.Init("Assets/sprite/gameclear.dds",1920.0f,1080.0f);

    // 最終スコア背景
    m_scoreBackRender.Init(
        "Assets/sprite/white.dds",
        500.0f,
        100.0f
    );

    m_scoreBackRender.SetPosition(
        Vector3(0.0f, 100.0f, 0.0f)
    );

    m_scoreBackRender.SetMulColor(
        Vector4(0.0f, 0.0f, 0.0f, 0.7f)
    );

    // 最終スコア文字
    m_scoreFontRender.SetPosition(
        Vector3(-200.0f, 0.0f, 0.0f)
    );
    
    return true;
}

void GameClear::Update()
{
    // 最終スコア
    wchar_t scoreText[64];

    swprintf_s(
        scoreText,
        64,
        L"SCORE : %06d",
        m_score
    );

    m_scoreFontRender.SetText(scoreText);

    // Aボタンでタイトルに戻る
    if (g_pad[0]->IsTrigger(enButtonA))
    {
        m_isRetry = true;
    }
}
void GameClear::Render(RenderContext& rc)
{
    m_spriteRender.Draw(rc);

    m_scoreBackRender.Draw(rc);

    m_scoreFontRender.Draw(rc);
}