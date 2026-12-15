#include "stdafx.h"
#include "Bullet.h"
#include "Enemy.h"
#include "Enemy2.h"
#include "Enemy3.h"
#include "Boss.h"
#include "EffectId.h"
#include "physics/Physics.h"
#include "sound/SoundSource.h"

namespace
{
    const float PLAYER_BULLET_SCALE = 0.5f;   // 弾のモデルの大きさ
    // 弾の速さの倍率（1.0が元の速さ。大きいほど速い）
    constexpr float BULLET_SPEED_RATE = 1.6f;

    // 弾が飛ぶ最大の距離（これを超えたら消える。短くすると、近づかないと当たらない）
    constexpr float BULLET_MAX_RANGE = 1200.0f;

    constexpr float ENEMY1_OFFSET_Y = 50.0f;
    constexpr float ENEMY1_RADIUS = 100.0f;
    constexpr float ENEMY1_UPPER_OFFSET_Y = 140.0f;

    constexpr float ENEMY3_RADIUS = 125.0f;
    constexpr float ENEMY3_UPPER_OFFSET_Y = 130.0f;

    constexpr float BOSS_OFFSET_Y = 225.0f;
    constexpr float BOSS_RADIUS = 140.0f;
    constexpr float BOSS_MID_OFFSET_Y = 160.0f;

    // 腰から下（足元）の当たり判定。低い位置を撃った弾も当たるようにする
    constexpr float BOSS_LOW_OFFSET_Y = 100.0f;
    constexpr float BOSS_LOW_RADIUS = 150.0f;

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

    m_modelRender.Init("Assets/modelData/bullet/bullet2.tkm", nullptr, 0, enModelUpAxisY);
    m_modelRender.SetScale(Vector3(PLAYER_BULLET_SCALE, PLAYER_BULLET_SCALE, PLAYER_BULLET_SCALE));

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

    // 弾の先を、飛ぶ向きに合わせる
    Quaternion rotation;
    rotation.SetRotationYFromDirectionXZ(m_direction);
    m_modelRender.SetRotation(rotation);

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

    // 飛んだ距離が最大を超えたら消す
    if (m_elapsedTime * m_speed * BULLET_SPEED_RATE >= BULLET_MAX_RANGE)
    {
        Deactivate();
        return;
    }

    if (m_elapsedTime >= m_lifeTime)
    {
        Deactivate();
        return;
    }

    Vector3 oldPosition = m_position;
    Vector3 newPosition = m_position + m_direction * (m_speed * BULLET_SPEED_RATE) * deltaTime;

    // 敵1との当たり判定
    Enemy* enemy = FindGO<Enemy>("enemy");

    if (enemy != nullptr && !enemy->IsDead())
    {
        Vector3 center = enemy->GetPosition();
        center.y += ENEMY1_OFFSET_Y;

        // 頭のあたりの球も調べる（上を狙った弾が抜けないように）
        Vector3 upperCenter = enemy->GetPosition();
        upperCenter.y += ENEMY1_UPPER_OFFSET_Y;

        if (HitSegmentSphere(oldPosition, newPosition, center, ENEMY1_RADIUS) ||
            HitSegmentSphere(oldPosition, newPosition, upperCenter, ENEMY1_RADIUS))
        {
            PlayHitSE();
            PlayEffect(EffectId::HIT_SPARK, newPosition);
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
            PlayEffect(EffectId::HIT_SPARK, newPosition);
            enemy2->TakeDamage(25);
            Deactivate();
            return;
        }
    }

    // 敵3（ジャンプ攻撃をする敵）との当たり判定：ジャンプ中は高さが上がる
    Enemy3* enemy3 = FindGO<Enemy3>("enemy3");

    // ジャンプで飛んでいる間は、ダメージを受けない（弾はすり抜ける）
    if (enemy3 != nullptr && !enemy3->IsDead() && !enemy3->IsInAir())
    {
        // 頭のあたりの球も調べる
        Vector3 upperCenter = enemy3->GetHitCenter();
        upperCenter.y += ENEMY3_UPPER_OFFSET_Y;

        if (HitSegmentSphere(oldPosition, newPosition, enemy3->GetHitCenter(), ENEMY3_RADIUS) ||
            HitSegmentSphere(oldPosition, newPosition, upperCenter, ENEMY3_RADIUS))
        {
            PlayHitSE();
            PlayEffect(EffectId::HIT_SPARK, newPosition);
            enemy3->TakeDamage(25);
            Deactivate();
            return;
        }
    }

    // Bossとの当たり判定
    Boss* boss = FindGO<Boss>("boss");

    // ジャンプで飛んでいる間は、ダメージを受けない（弾はすり抜ける）
    if (boss != nullptr && !boss->IsInAir())
    {
        // 上半身の球
        const float bossOffsetY = boss->GetHitOffsetY();

        // ボスの向きによって位置がずれないように、横のずらしはせず、球を大きくして覆う
        Vector3 center = boss->GetPosition();
        center.y += BOSS_OFFSET_Y + bossOffsetY;

        // 胸のあたりの球
        Vector3 midCenter = boss->GetPosition();
        midCenter.y += BOSS_MID_OFFSET_Y + bossOffsetY;

        // 腰から下の球
        Vector3 lowCenter = boss->GetPosition();
        lowCenter.y += BOSS_LOW_OFFSET_Y + bossOffsetY;

        if (HitSegmentSphere(oldPosition, newPosition, center, BOSS_RADIUS) ||
            HitSegmentSphere(oldPosition, newPosition, midCenter, BOSS_RADIUS) ||
            HitSegmentSphere(oldPosition, newPosition, lowCenter, BOSS_LOW_RADIUS))
        {
            PlayHitSE();
            PlayEffect(EffectId::HIT_SPARK, newPosition);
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