#include "stdafx.h"
#include "AmmoHud.h"
#include "HudLayout.h"
#include <cstdio>
#include <cmath>

namespace
{
    // 弾がこの数以下になったら、数字を赤くする
    constexpr int LOW_AMMO = 5;

    // 弾の絵：残りが少ないと1発、半分以下だと3発、それより多いと5発
    constexpr int ICON_COUNT = 3;
    const char* ICON_PATHS[ICON_COUNT] =
    {
        "Assets/sprite/hud_ammo_icon1.dds",
        "Assets/sprite/hud_ammo_icon3.dds",
        "Assets/sprite/hud_ammo_icon5.dds",
    };
    const float ICON_WIDTHS[ICON_COUNT] = { 48.0f, 80.0f, 124.0f };
    const float ICON_HEIGHTS[ICON_COUNT] = { 100.0f, 96.0f, 96.0f };
}

bool AmmoHud::Start()
{
    const float plateScale = HudLayout::AMMO_PLATE_WIDTH / 1600.0f;
    const float plateLeft = HudLayout::AMMO_PLATE_X - HudLayout::AMMO_PLATE_WIDTH * 0.5f;

    m_plateRender.Init("Assets/sprite/result_plate.dds", 1600.0f, 152.0f);
    m_plateRender.SetPosition(Vector3(HudLayout::AMMO_PLATE_X, HudLayout::AMMO_PLATE_Y, 0.0f));
    m_plateRender.SetScale(Vector3(plateScale, plateScale, 1.0f));
    m_plateRender.Update();

    WarnIfMissing("Assets/sprite/hud_ammo.dds");
    WarnIfMissing("Assets/sprite/hud_reload.dds");
    m_labelRender.Init("Assets/sprite/hud_ammo.dds", 96.0f, HudLayout::HP_LABEL_HEIGHT);
    m_labelRender.SetPivot(Vector2(0.0f, 0.5f));
    m_labelRender.SetPosition(Vector3(plateLeft + HudLayout::AMMO_LABEL_OFFSET_X, HudLayout::AMMO_PLATE_Y, 0.0f));
    m_labelRender.SetScale(Vector3(HudLayout::AMMO_LABEL_SCALE, HudLayout::AMMO_LABEL_SCALE, 1.0f));
    m_labelRender.Update();

    for (int i = 0; i < ICON_COUNT; i++)
    {
        m_iconRenders[i].Init(ICON_PATHS[i], ICON_WIDTHS[i], ICON_HEIGHTS[i]);
        m_iconRenders[i].SetPosition(Vector3(plateLeft + HudLayout::AMMO_ICON_OFFSET_X, HudLayout::AMMO_PLATE_Y + 4.0f, 0.0f));
        m_iconRenders[i].Update();
    }

    m_reloadRender.Init("Assets/sprite/hud_reload.dds", 216.0f, HudLayout::HP_LABEL_HEIGHT);
    m_reloadRender.SetPosition(Vector3(HudLayout::AMMO_PLATE_X, HudLayout::AMMO_RELOAD_Y, 0.0f));

    m_digits.SetScale(HudLayout::AMMO_DIGIT_SCALE);
    m_digits.SetPosition(Vector3(plateLeft + HudLayout::AMMO_DIGIT_OFFSET_X, HudLayout::AMMO_PLATE_Y, 0.0f));
    m_digits.SetText("00 / 00");

    return true;
}

void AmmoHud::Update()
{
    m_timer += 1.0f / 60.0f;

    char text[32];
    sprintf_s(text, 32, "%d / %d", m_ammo, m_maxAmmo);
    m_digits.SetText(text);

    if (m_ammo <= LOW_AMMO)
    {
        m_digits.SetColor(Vector4(1.0f, 0.35f, 0.3f, 1.0f));
    }
    else
    {
        m_digits.SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    }

    // リロード中の文字は、点滅する
    m_reloadRender.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, 0.65f + 0.35f * sinf(m_timer * 10.0f)));
    m_reloadRender.Update();
}

void AmmoHud::Render(RenderContext& rc)
{
    m_plateRender.Draw(rc);

    // 残りに合わせて、弾の絵を選ぶ
    int icon = 2;
    if (m_ammo <= LOW_AMMO)
    {
        icon = 0;
    }
    else if (m_ammo * 2 <= m_maxAmmo)
    {
        icon = 1;
    }
    m_iconRenders[icon].Draw(rc);

    m_labelRender.Draw(rc);
    m_digits.Draw(rc);

    if (m_isReloading)
    {
        m_reloadRender.Draw(rc);
    }
}