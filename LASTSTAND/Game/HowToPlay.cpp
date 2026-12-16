#include "stdafx.h"
#include "HowToPlay.h"
#include "Title.h"
#include "ScreenMotion.h"

bool HowToPlay::Start()
{
    m_spriteRender.Init("Assets/sprite/howtoplay.dds", 1920.0f, 1080.0f);

    // 暗い画面から見えてくる動き
    ScreenFade* fade = NewGO<ScreenFade>(20);
    fade->Init(0.5f);

    return true;
}

void HowToPlay::Update()
{
    // Aボタンでタイトルに戻る
    if (g_pad[0]->IsTrigger(enButtonA))
    {
        NewGO<Title>(0, "title");
        DeleteGO(this);
        return;
    }
}

void HowToPlay::Render(RenderContext& rc)
{
    m_spriteRender.Draw(rc);
}