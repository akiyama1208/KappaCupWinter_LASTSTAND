#pragma once
#include <cmath>

// ジャンプ攻撃の着地範囲を、地面に赤い円の画像で見せる部品
// 使い方：敵が毎フレーム JumpRangeMarker::Show(...) を呼ぶ。呼ばれなくなると自動で消える
class JumpRangeMarker : public IGameObject
{
public:
    // 着地点の中心と半径を知らせる（毎フレーム呼ぶ）。strength：0〜1（脈打つ強さ）
    static void Show(const Vector3& center, float radius, float strength)
    {
        JumpRangeMarker* marker = FindGO<JumpRangeMarker>("jumpRangeMarker");
        if (marker == nullptr)
        {
            marker = NewGO<JumpRangeMarker>(6, "jumpRangeMarker");
        }
        marker->m_center = center;
        marker->m_radius = radius;
        marker->m_strength = strength;
        marker->m_showTimer = SHOW_HOLD_TIME;
    }

    bool Start() override
    {
        // 半透明で描く平らな円盤（tkmは、一辺200の正方形。半径100に画像の円がぴったり入る）
        m_disc.SetRaytracingWorld(false);
        m_disc.IniTranslucent(
            "Assets/effect/range_disc.tkm",
            nullptr, 0, enModelUpAxisY, false);
        m_disc.SetShadowCasterFlag(false);
        m_disc.SetPosition(Vector3(0.0f, -10000.0f, 0.0f));
        m_disc.Update();
        return true;
    }

    void Update() override
    {
        const float deltaTime = g_gameTime->GetFrameDeltaTime();
        m_time += deltaTime;
        if (m_showTimer > 0.0f)
        {
            m_showTimer -= deltaTime;
        }
    }

    void Render(RenderContext& rc) override
    {
        if (m_showTimer <= 0.0f)
        {
            return;
        }

        // 着地が近づくほど、ゆっくり脈打つ幅を大きくする
        const float pulse = 1.0f + 0.03f * m_strength * std::sin(m_time * 10.0f);
        const float scale = (m_radius / MODEL_HALF_SIZE) * pulse;

        m_disc.SetPosition(Vector3(m_center.x, m_center.y + GROUND_OFFSET, m_center.z));
        m_disc.SetScale(Vector3(scale, 1.0f, scale));
        m_disc.Update();
        m_disc.Draw(rc);
    }

private:
    static constexpr float MODEL_HALF_SIZE = 100.0f;   // range_disc.tkm の半分の大きさ
    static constexpr float GROUND_OFFSET = 8.0f;       // 地面に埋まらないように少し上に出す
    static constexpr float SHOW_HOLD_TIME = 0.1f;      // 呼ばれなくなってから消えるまでの時間（秒）

    ModelRender m_disc;
    Vector3 m_center;
    float   m_radius = 300.0f;
    float   m_strength = 1.0f;
    float   m_showTimer = 0.0f;
    float   m_time = 0.0f;
};