#pragma once
#include <cmath>

// ジャンプ攻撃の着地範囲を、地面に赤い輪（点の並び）で見せる部品
// 使い方：敵が毎フレーム JumpRangeMarker::Show(...) を呼ぶ。呼ばれなくなると自動で消える
class JumpRangeMarker : public IGameObject
{
public:
    // 着地点の中心と半径を知らせる（毎フレーム呼ぶ）。strength：0〜1（濃さ）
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
        for (int i = 0; i < DOT_COUNT; i++)
        {
            m_dots[i].Init("Assets/sprite/white.dds", DOT_SIZE, DOT_SIZE);
        }
        return true;
    }

    void Update() override
    {
        m_time += 1.0f / 60.0f;
        if (m_showTimer > 0.0f)
        {
            m_showTimer -= 1.0f / 60.0f;
        }
    }

    void Render(RenderContext& rc) override
    {
        if (m_showTimer <= 0.0f)
        {
            return;
        }

        const Matrix& viewProj = g_camera3D->GetViewProjectionMatrix();
        const Vector3 cameraPosition = g_camera3D->GetPosition();
        const float halfW = static_cast<float>(g_graphicsEngine->GetFrameBufferWidth()) * 0.5f;
        const float halfH = static_cast<float>(g_graphicsEngine->GetFrameBufferHeight()) * 0.5f;

        // ゆっくり点滅させる
        const float pulse = 0.65f + 0.35f * std::sin(m_time * 10.0f);
        const float alpha = m_strength * pulse;

        for (int i = 0; i < DOT_COUNT; i++)
        {
            const float angle = (6.2831853f * i) / DOT_COUNT;
            Vector3 world(
                m_center.x + std::cos(angle) * m_radius,
                m_center.y + GROUND_OFFSET,
                m_center.z + std::sin(angle) * m_radius);

            Vector4 clip(world.x, world.y, world.z, 1.0f);
            viewProj.Apply(clip);
            if (clip.w <= 0.1f)
            {
                continue;   // カメラの後ろ
            }

            Vector3 toCamera = world - cameraPosition;
            float scale = 1500.0f / toCamera.Length();
            if (scale < 0.5f) scale = 0.5f;
            if (scale > 2.0f) scale = 2.0f;

            m_dots[i].SetPosition(Vector3((clip.x / clip.w) * halfW, (clip.y / clip.w) * halfH, 0.0f));
            m_dots[i].SetScale(Vector3(scale, scale, 1.0f));
            m_dots[i].SetMulColor(Vector4(1.0f, 0.15f, 0.1f, alpha));
            m_dots[i].Update();
            m_dots[i].Draw(rc);
        }
    }

private:
    static constexpr int   DOT_COUNT = 56;           // 輪を作る点の数
    static constexpr float DOT_SIZE = 14.0f;         // 点の大きさ（画面のピクセル）
    static constexpr float GROUND_OFFSET = 5.0f;     // 地面より少し上に出す
    static constexpr float SHOW_HOLD_TIME = 0.1f;    // 呼ばれなくなってから消えるまでの時間（秒）

    SpriteRender m_dots[DOT_COUNT];
    Vector3 m_center;
    float   m_radius = 300.0f;
    float   m_strength = 1.0f;
    float   m_showTimer = 0.0f;
    float   m_time = 0.0f;
};