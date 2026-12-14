#pragma once

class Player;

class BackGround : public IGameObject
{
public:
    BackGround() {}
    ~BackGround() {}

public:
    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;

private:
    static const int MAX_SECTION = 32;

    ModelRender m_groundRender;                  // 地面（常に描く）
    ModelRender m_sections[MAX_SECTION];         // 区間ごとの建物や小物
    bool m_sectionVisible[MAX_SECTION] = {};     // 今フレームに描く区間
    ModelRender m_collisionModelRender;          // 当たり判定用の箱（描かない）
    PhysicsStaticObject physicsStaticObject;
    Player* m_player = nullptr;
    float m_maxProgressX = -1.0e9f;              // 進んだ一番奥のX座標
};
