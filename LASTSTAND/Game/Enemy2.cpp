#include "stdafx.h"
#include "HudLayout.h"
#include "Enemy2.h"
#include "Player.h"
#include "CorpseBlock.h"
#include "EnemyBulletPool.h"
#include "SoundId.h"
#include "EffectId.h"
#include "SceneSound.h"
#include "Damage.h"
#include "HealItem.h"
#include <cmath>

namespace
{
    constexpr float PLAYER_RADIUS = 40.0f;   // プレイヤーのカプセルの半径
    constexpr float MAX_AIM_PITCH = 0.7f;          // 銃口を下へ向ける最大の角度（ラジアン。約40度）
    constexpr float AIM_PITCH_FOLLOW = 8.0f;       // 傾きに追いつく速さ
    constexpr float MUZZLE_PITCH_OFFSET = 0.0f;    // 銃口の向きの微調整（ラジアン。まだ上を向いて見えるなら、増やす）
    constexpr float AIM_PIVOT_HEIGHT = 450.0f;     // 傾ける軸の高さ（モデル座標）
}

bool Enemy2::Start()
{
    m_position = m_hasSpawnPosition ? m_spawnPosition : Vector3(6000.0f, 0.0f, 50.0f);

    m_player = FindGO<Player>("player");
    m_enemyBulletPool = FindGO<EnemyBulletPool>("enemyBulletPool");

    m_animationClips[enAnimationClip_Idle].Load("Assets/animData/drone_idle.tka");
    m_animationClips[enAnimationClip_Idle].SetLoopFlag(true);
    m_animationClips[enAnimationClip_Walk].Load("Assets/animData/drone_walk.tka");
    m_animationClips[enAnimationClip_Walk].SetLoopFlag(true);
    m_animationClips[enAnimationClip_WalkBack].Load("Assets/animData/drone_walk_back.tka");
    m_animationClips[enAnimationClip_WalkBack].SetLoopFlag(true);
    m_animationClips[enAnimationClip_Attack].Load("Assets/animData/drone_attack.tka");
    m_animationClips[enAnimationClip_Attack].SetLoopFlag(false);
    m_animationClips[enAnimationClip_Death].Load("Assets/animData/drone_death_inplace.tka");
    m_animationClips[enAnimationClip_Death].SetLoopFlag(false);
    m_animationClips[enAnimationClip_Hit].Load("Assets/animData/drone_hit.tka");
    m_animationClips[enAnimationClip_Hit].SetLoopFlag(false);

    // レイトレの対象にしない（ゲームを始めた直後に、前の位置に薄く残るのを防ぐ）
    m_modelRender.SetRaytracingWorld(false);
    m_modelRender.Init("Assets/modelData/MilitaryDrone_TKM/MilitaryDrone.tkm",
        m_animationClips, enAnimationClip_Num, enModelUpAxisY);
    m_modelRender.SetScale(Vector3(m_modelScale, m_modelScale, m_modelScale));
    m_modelPosition = Vector3(m_position.x, m_position.y + m_modelOffsetY, m_position.z);
    m_modelRender.SetPosition(m_modelPosition);
    m_modelRender.Update();

    m_characterController.Init(190.0f * m_modelScale, 620.0f * m_modelScale, m_position);

    m_hpLabelRender.Init("Assets/sprite/hud_enemy.dds", 244.0f, HudLayout::HP_LABEL_HEIGHT);
    m_hpLabelRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpLabelRender.SetPosition(Vector3(HudLayout::ENEMY_LABEL_X, HudLayout::ENEMY_LABEL_Y, 0.0f));
    m_hpLabelRender.Update();

    m_hpBarBackRender.Init("Assets/sprite/white.dds", HudLayout::ENEMY_BAR_WIDTH, HudLayout::ENEMY_BAR_HEIGHT);
    m_hpBarBackRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarBackRender.SetPosition(Vector3(HudLayout::ENEMY_BAR_X, HudLayout::ENEMY_BAR_Y, 0.0f));
    m_hpBarBackRender.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 1.0f));

    m_hpBarRender.Init("Assets/sprite/white.dds", HudLayout::ENEMY_BAR_WIDTH, HudLayout::ENEMY_BAR_HEIGHT);
    m_hpBarRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarRender.SetPosition(Vector3(HudLayout::ENEMY_BAR_X, HudLayout::ENEMY_BAR_Y, 0.0f));
    m_hpBarRender.SetMulColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));

    return true;
}

void Enemy2::Update()
{
    const float deltaTime = 1.0f / 60.0f;

    float hpRate = (float)m_hp / m_maxHp;
    m_hpBarRender.SetScale(Vector3(hpRate, 1.0f, 1.0f));

    if (hpRate > 0.5f)
    {
        m_hpBarRender.SetMulColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));
    }
    else if (hpRate > 0.25f)
    {
        m_hpBarRender.SetMulColor(Vector4(1.0f, 1.0f, 0.0f, 1.0f));
    }
    else if (hpRate > 0.0f)
    {
        m_hpBarRender.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, 1.0f));
    }

    m_hpBarBackRender.Update();
    m_hpBarRender.Update();

    // 倒されたら死亡アニメーションを最後まで再生してから消す
    if (m_isDead)
    {
        // 倒れている間も、プレイヤーが体の中を通り抜けないようにする
        PushPlayerOutOfCorpse(m_player, m_position, 190.0f * m_modelScale + PLAYER_RADIUS);

        m_deathTimer += deltaTime;
        m_animationState = enAnimationState_Death;

        // 倒れて地面に着く瞬間の音
        if (PassedTime(m_deathTimer, deltaTime, 4.3f))
        {
            PlaySE(SoundId::BODY_KNEE, SoundVolume::BODY_KNEE);
        }
        if (PassedTime(m_deathTimer, deltaTime, 5.75f))
        {
            PlaySE(SoundId::BODY_FALL_LIGHT, SoundVolume::BODY_FALL_LIGHT);
        }
        // 消える瞬間に爆発させる（エフェクトの立ち上がりの分だけ少し早めに出す）
        if (PassedTime(m_deathTimer, deltaTime, m_deathTime - EffectId::EXPLOSION_LEAD_TIME))
        {
            PlayEffect(EffectId::ENEMY_EXPLOSION, Vector3(m_position.x, m_position.y + EffectId::EXPLOSION_HEIGHT, m_position.z));
            SceneSound::PlayEffect(SceneSound::enSound_EnemyExplosion);
        }
        m_aimPitch = 0.0f;
        ApplyModelTransform();
        PlayAnimation();
        m_modelRender.Update();

        if (m_deathTimer >= m_deathTime)
        {
            // 倒れ終わったら、確率で回復アイテムを落とす
            HealItem::TrySpawn(m_position, Damage::HEAL_DROP_PERCENT);
            DeleteGO(this);
        }
        return;
    }

    if (m_player == nullptr)
    {
        return;
    }

    // プレイヤーがゲームオーバーなら、攻撃や移動はやめる。いまのアニメーションは最後まで再生する
    if (m_player->IsGameOver())
    {
        if (m_animationState == enAnimationState_Walk || m_animationState == enAnimationState_WalkBack)
        {
            m_animationState = enAnimationState_Idle;
        }
        PlayAnimation();
        m_modelRender.Update();
        return;
    }

    Vector3 direction = m_player->position - m_position;
    direction.y = 0.0f;
    float distance = direction.Length();

    // プレイヤーの方を向く
    if (distance > 0.001f)
    {
        Vector3 normalizedDirection = direction;
        normalizedDirection.Normalize();
        m_rotation.SetRotationYFromDirectionXZ(normalizedDirection);
    }

    if (m_isHit)
    {
        m_hitTimer += deltaTime;
        if (m_hitTimer >= m_hitTime)
        {
            m_isHit = false;
            m_hitTimer = 0.0f;
        }
    }

    if (m_isHit)
    {
        // 被弾中：その場で止まり、攻撃は中断する
        m_moveSpeed = Vector3::Zero;
        m_animationState = enAnimationState_Hit;
    }
    else if (distance < m_retreatDistance)
    {
        // 近すぎるのでプレイヤーから離れる
        Vector3 away = m_position - m_player->position;
        away.y = 0.0f;
        away.Normalize();
        m_moveSpeed = m_avoider.Steer(m_position, away, 190.0f * m_modelScale, 300.0f) * m_retreatSpeed;   // 後ろに障害物があれば、横へよけながら下がる
        m_animationState = enAnimationState_WalkBack;
    }
    else if (distance <= m_attackRange)
    {
        // ちょうどよい距離なので止まって撃つ
        m_moveSpeed = Vector3::Zero;
        m_animationState = enAnimationState_Attack;
    }
    else if (distance <= m_detectionRange)
    {
        // 遠いので射程まで近づく
        direction.Normalize();
        m_moveSpeed = m_avoider.Steer(m_position, direction, 190.0f * m_modelScale, distance - 150.0f) * m_moveSpeedValue;
        m_animationState = enAnimationState_Walk;
    }
    else
    {
        m_moveSpeed = Vector3::Zero;
        m_animationState = enAnimationState_Idle;
    }

    // 攻撃：アニメ開始から一定時間後に頭の銃口から1発
    if (m_animationState == enAnimationState_Attack)
    {
        m_attackTimer += deltaTime;

        if (m_attackTimer >= m_attackInterval)
        {
            m_attackTimer = 0.0f;
            m_attackElapsed = 0.0f;
            m_hasShot = false;
            m_previousAnimationState = -1;   // 攻撃アニメを最初から再生し直す
        }

        m_attackElapsed += deltaTime;

        if (!m_hasShot && m_attackElapsed >= m_shootDelay)
        {
            Shoot();
            m_hasShot = true;
        }
    }
    else if (m_animationState == enAnimationState_WalkBack)
    {
        // 距離をとって下がりながら、一定の間隔で撃つ
        m_attackTimer += deltaTime;
        m_attackElapsed = 0.0f;
        m_hasShot = false;

        if (m_attackTimer >= m_attackInterval)
        {
            m_attackTimer = 0.0f;
            Shoot();
        }
    }
    else
    {
        m_attackTimer = m_attackInterval;
        m_attackElapsed = 0.0f;
        m_hasShot = false;
    }

    const Vector3 prevPosition = m_position;
    m_position = m_characterController.Execute(m_moveSpeed, deltaTime);
    m_avoider.Update(prevPosition, m_position, m_moveSpeed,
        m_animationState == enAnimationState_Walk || m_animationState == enAnimationState_WalkBack, deltaTime);

    UpdateAimPitch(distance, deltaTime);
    ApplyModelTransform();
    PlayAnimation();
    m_modelRender.Update();
}

void Enemy2::PlayAnimation()
{
    if (m_animationState == m_previousAnimationState)
    {
        return;
    }

    switch (m_animationState)
    {
    case enAnimationState_Idle:   m_modelRender.PlayAnimation(enAnimationClip_Idle);   break;
    case enAnimationState_Walk:   m_modelRender.PlayAnimation(enAnimationClip_Walk);   break;
    case enAnimationState_Attack: m_modelRender.PlayAnimation(enAnimationClip_Attack); break;
    case enAnimationState_Death:  m_modelRender.PlayAnimation(enAnimationClip_Death);  break;
    case enAnimationState_Hit:    m_modelRender.PlayAnimation(enAnimationClip_Hit);    break;
    case enAnimationState_WalkBack: m_modelRender.PlayAnimation(enAnimationClip_WalkBack); break;
    }

    m_previousAnimationState = m_animationState;
}

// 撃つとき、銃口がプレイヤーの体の方を向くように、モデル全体を前へ傾ける角度を決める
void Enemy2::UpdateAimPitch(float distance, float deltaTime)
{
    float targetPitch = 0.0f;

    if (m_animationState == enAnimationState_Attack && distance > 0.001f)
    {
        const float muzzleHeight = m_position.y + m_modelOffsetY + 902.0f * m_modelScale;
        const float targetHeight = m_player->position.y + EffectId::PLAYER_AIM_HEIGHT;

        // 銃口から見たプレイヤーの角度（下を向くほど大きい）
        targetPitch = atan2f(muzzleHeight - targetHeight, distance) + MUZZLE_PITCH_OFFSET;

        if (targetPitch < 0.0f) targetPitch = 0.0f;
        if (targetPitch > MAX_AIM_PITCH) targetPitch = MAX_AIM_PITCH;
    }

    // なめらかに傾ける
    float follow = AIM_PITCH_FOLLOW * deltaTime;
    if (follow > 1.0f) follow = 1.0f;
    m_aimPitch += (targetPitch - m_aimPitch) * follow;
}

// 左右の向きに、上下の傾きを足して、モデルに渡す
void Enemy2::ApplyModelTransform()
{
    // 体の中ほどを軸に傾ける（頭だけが大きく前に出ないように、位置を補正する）
    Vector3 pivot(0.0f, AIM_PIVOT_HEIGHT * m_modelScale, 0.0f);

    // 左右の向き a に、モデルの左右の軸まわりの傾き（sp, cp）を、先にかける
    const float sp = sinf(m_aimPitch * 0.5f);
    const float cp = cosf(m_aimPitch * 0.5f);
    const Quaternion& a = m_rotation;

    Quaternion q;
    q.x = a.w * sp + a.x * cp;
    q.y = a.y * cp + a.z * sp;
    q.z = a.z * cp - a.y * sp;
    q.w = a.w * cp - a.x * sp;
    m_modelRotation = q;

    Vector3 pivotYaw = pivot;
    m_rotation.Apply(pivotYaw);
    Vector3 pivotPitch = pivot;
    m_modelRotation.Apply(pivotPitch);

    m_modelPosition = Vector3(m_position.x, m_position.y + m_modelOffsetY, m_position.z) + pivotYaw - pivotPitch;

    m_modelRender.SetRotation(m_modelRotation);
    m_modelRender.SetPosition(m_modelPosition);
}

// 頭の銃口（モデル座標 0, 902, 173）をワールド座標にする（傾きも含める）
Vector3 Enemy2::GetMuzzlePosition() const
{
    Vector3 local(0.0f, 902.0f * m_modelScale, 173.0f * m_modelScale);
    Quaternion rot = m_modelRotation;
    rot.Apply(local);
    return m_modelPosition + local;
}

void Enemy2::Shoot()
{
    if (m_enemyBulletPool == nullptr)
    {
        return;
    }

    Vector3 muzzle = GetMuzzlePosition();
    Vector3 target = m_player->position;
    target.y += EffectId::PLAYER_AIM_HEIGHT;   // 足元ではなく、体のあたりを狙う
    Vector3 bulletDirection = target - muzzle;
    bulletDirection.Normalize();

    m_enemyBulletPool->Shoot(muzzle, bulletDirection, Damage::ENEMY2_BULLET);

    PlaySE(SoundId::ENEMY_SHOOT, SoundVolume::EXISTING);
}

void Enemy2::Render(RenderContext& rc)
{
    m_modelRender.Draw(rc);

    m_hpLabelRender.Draw(rc);

    m_hpBarBackRender.Draw(rc);
    m_hpBarRender.Draw(rc);
}

void Enemy2::TakeDamage(int damage)
{
    if (m_hp <= 0)
    {
        return;
    }

    m_hp -= damage;

    if (m_hp <= 0)
    {
        m_hp = 0;

        PlaySE(SoundId::ENEMY_DEAD, SoundVolume::EXISTING);

        m_isDead = true;
        m_isHit = false;
        m_deathTimer = 0.0f;
        m_moveSpeed = Vector3::Zero;
        m_animationState = enAnimationState_Death;
        m_previousAnimationState = -1;
        return;
    }

    if (!m_isHit)
    {
        m_isHit = true;
        m_hitTimer = 0.0f;
    }
}