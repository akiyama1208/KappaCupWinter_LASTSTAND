#include "stdafx.h"
#include "Bullet.h"
#include "Enemy.h"
#include "Enemy2.h"
#include "Enemy3.h"
#include "Boss.h"
#include "physics/Physics.h"
#include "sound/SoundSource.h"

namespace
{
    constexpr float ENEMY1_OFFSET_Y = 50.0f;
    constexpr float ENEMY1_RADIUS = 100.0f;

    constexpr float ENEMY3_RADIUS = 125.0f;

    constexpr float BOSS_OFFSET_Y = 225.0f;
    constexpr float BOSS_OFFSET_X = -50.0f;
    constexpr float BOSS_RADIUS = 100.0f;

    // 腰から下（足元）の当たり判定。低い位置を撃った弾も当たるようにする
    constexpr float BOSS_LOW_OFFSET_Y = 100.0f;
    constexpr float BOSS_LOW_RADIUS = 130.0f;

    // 線分(oldPos→newPos)と球(center, radius)が当たっているか
    bool HitSegmentSphere(
        const Vector3& oldPos,
        const Vector3& newPos,
        const Vector3& center,
        float radius)
    {
        Vector3 toCenter = center - oldPos;
        Vector3 move = newPos - oldPos;

        float moveLengthSq = move.Dot(move);
        float t = 0.0f;

        if (moveLengthSq > 0.0f)
        {
            t = toCenter.Dot(move) / moveLengthSq;

            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
        }

        Vector3 closestPosition = oldPos + move * t;

        return (center - closestPosition).Length() < radius;
    }

    // 命中SEを再生
    void PlayHitSE()
    {
        SoundSource* se = NewGO<SoundSource>(0);
        se->Init(3);
        se->SetVolume(3.5f);
        se->Play(false);
    }
}

Bullet::Bullet()
{
}

Bullet::~Bullet()
{
}

// プール用の初期化
void Bullet::InitPool()
{
    if (m_isInitialized)
    {
        return;
    }

    m_collider.Create(10.0f);

    m_modelRender.Init("Assets/modelData/bullet/bullet.tkm");

    m_isInitialized = true;
    m_isActive = false;
}

// 弾を発射する
void Bullet::Activate(
    const Vector3& position,
    const Vector3& direction,
    const Vector3& aimOrigin,
    const Vector3& aimDirection)
{
    if (!m_isInitialized)
    {
        return;
    }

    m_position = position;
    m_direction = direction;
    m_direction.Normalize();

    m_aimOrigin = aimOrigin;
    m_aimDirection = aimDirection;
    m_aimDirection.Normalize();

    m_elapsedTime = 0.0f;
    m_isActive = true;

    m_modelRender.SetPosition(m_position);
    m_modelRender.Update();
}

// 弾を使用停止にする
void Bullet::Deactivate()
{
    m_isActive = false;
}

void Bullet::Update()
{
    if (!m_isActive) return;

    const float deltaTime = 1.0f / 60.0f;

    m_elapsedTime += deltaTime;

    if (m_elapsedTime >= m_lifeTime)
    {
        Deactivate();
        return;
    }

    Vector3 oldPosition = m_position;
    Vector3 newPosition = m_position + m_direction * m_speed * deltaTime;

    // 敵1との当たり判定
    Enemy* enemy = FindGO<Enemy>("enemy");

    if (enemy != nullptr && !enemy->IsDead())
    {
        Vector3 center = enemy->GetPosition();
        center.y += ENEMY1_OFFSET_Y;

        if (HitSegmentSphere(oldPosition, newPosition, center, ENEMY1_RADIUS))
        {
            PlayHitSE();
            enemy->TakeDamage(25);
            Deactivate();
            return;
        }
    }

    // 敵2（ドローン）との当たり判定
    Enemy2* enemy2 = FindGO<Enemy2>("enemy2");

    if (enemy2 != nullptr && !enemy2->IsDead())
    {
        if (HitSegmentSphere(oldPosition, newPosition, enemy2->GetHitCenter(), enemy2->GetHitRadius()))
        {
            PlayHitSE();
            enemy2->TakeDamage(25);
            Deactivate();
            return;
        }
    }

    // 敵3（ジャンプ攻撃をする敵）との当たり判定：ジャンプ中は高さが上がる
    Enemy3* enemy3 = FindGO<Enemy3>("enemy3");

    if (enemy3 != nullptr && !enemy3->IsDead())
    {
        if (HitSegmentSphere(oldPosition, newPosition, enemy3->GetHitCenter(), ENEMY3_RADIUS))
        {
            PlayHitSE();
            enemy3->TakeDamage(25);
            Deactivate();
            return;
        }
    }

    // Bossとの当たり判定
    Boss* boss = FindGO<Boss>("boss");

    if (boss != nullptr)
    {
        // 上半身の球
        const float bossOffsetY = boss->GetHitOffsetY();

        Vector3 center = boss->GetPosition();
        center.x += BOSS_OFFSET_X;
        center.y += BOSS_OFFSET_Y + bossOffsetY;

        // 腰から下の球
        Vector3 lowCenter = boss->GetPosition();
        lowCenter.x += BOSS_OFFSET_X;
        lowCenter.y += BOSS_LOW_OFFSET_Y + bossOffsetY;

        if (HitSegmentSphere(oldPosition, newPosition, center, BOSS_RADIUS) ||
            HitSegmentSphere(oldPosition, newPosition, lowCenter, BOSS_LOW_RADIUS))
        {
            PlayHitSE();
            boss->TakeDamage(25);
            Deactivate();
            return;
        }
    }

    // 壁との当たり判定
    Vector3 hitPos;

    if (PhysicsWorld::GetInstance()->RayTest(oldPosition, newPosition, hitPos))
    {
        Deactivate();
        return;
    }

    // 弾の位置を更新
    m_position = newPosition;

    m_modelRender.SetPosition(m_position);
    m_modelRender.Update();
}

void Bullet::Render(RenderContext& rc)
{
    // 使用中の弾だけ描画
    if (!m_isActive)
    {
        return;
    }

    m_modelRender.Draw(rc);
}