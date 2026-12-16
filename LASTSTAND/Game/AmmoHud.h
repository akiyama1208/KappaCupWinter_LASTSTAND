#pragma once
#include "DigitText.h"

// 画面の右下の、残弾の表示（板、「残弾」の文字、数字、リロード中の文字）
class AmmoHud : public IGameObject
{
public:
    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;

    // プレイヤーから、毎フレーム教えてもらう
    void Set(int ammo, int maxAmmo, bool isReloading)
    {
        m_ammo = ammo;
        m_maxAmmo = maxAmmo;
        m_isReloading = isReloading;
    }

private:
    SpriteRender m_plateRender;
    SpriteRender m_labelRender;
    SpriteRender m_reloadRender;
    SpriteRender m_iconRenders[3];   // 弾の絵（1発、3発、5発）
    DigitText    m_digits;

    int   m_ammo = 0;
    int   m_maxAmmo = 0;
    bool  m_isReloading = false;
    float m_timer = 0.0f;
};
