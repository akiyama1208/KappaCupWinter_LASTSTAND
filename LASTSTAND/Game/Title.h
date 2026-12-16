#pragma once

class Title : public IGameObject
{
public:
    Title();
    ~Title();

    bool Start();
    void Update();
    void Render(RenderContext& rc) override;

private:
    // メニューの項目
    enum EnMenu
    {
        enMenu_Start,      // ゲームスタート
        enMenu_HowToPlay,  // 遊び方説明
        enMenu_Num,
    };

    SpriteRender m_bgRender;
    SpriteRender m_logoRender;
    SpriteRender m_buttonRenders[enMenu_Num];
    SpriteRender m_cursorRender;
    SpriteRender m_hintRender;
    SoundSource* titleBGM = nullptr;

    int   m_selected = enMenu_Start;   // 選んでいる項目
    float m_timer = 0.0f;
    float m_prevStickY = 0.0f;
};