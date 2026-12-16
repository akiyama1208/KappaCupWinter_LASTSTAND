#include "stdafx.h"
#include "Enemy2.h"
#include "Player.h"
#include "EnemyBulletPool.h"
#include "SoundId.h"
#include "EffectId.h"
#include "Damage.h"
#include "HealItem.h"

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
    m_animationClips[enAnimationClip_Death].Load("Assets/animData/drone_death.tka");
    m_animationClips[enAnimationClip_Death].SetLoopFlag(false);
    m_animationClips[enAnimationClip_Hit].Load("Assets/animData/drone_hit.tka");
    m_animationClips[enAnimationClip_Hit].SetLoopFlag(false);

    m_modelRender.Init("Assets/modelData/MilitaryDrone_TKM/MilitaryDrone.tkm",
        m_animationClips, enAnimationClip_Num, enModelUpAxisY);
    m_modelRender.SetScale(Vector3(m_modelScale, m_modelScale, m_modelScale));
    m_modelRender.SetPosition(Vector3(m_position.x, m_position.y + m_modelOffsetY, m_position.z));
    m_modelRender.Update();

    m_characterController.Init(190.0f * m_modelScale, 620.0f * m_modelScale, m_position);

    m_hpBarBackRender.Init("Assets/sprite/white.dds", 200.0f, 15.0f);
    m_hpBarBackRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarBackRender.SetPosition(Vector3(-50.0f, 480.0f, 0.0f));
    m_hpBarBackRender.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 1.0f));

    m_hpBarRender.Init("Assets/sprite/white.dds", 200.0f, 15.0f);
    m_hpBarRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarRender.SetPosition(Vector3(-50.0f, 480.0f, 0.0f));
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
        }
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

    if (m_player == nullptr || m_player->IsGameOver())
    {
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
        m_modelRender.SetRotation(m_rotation);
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
        m_moveSpeed = away * m_retreatSpeed;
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
        m_moveSpeed = direction * m_moveSpeedValue;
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
    else
    {
        m_attackTimer = m_attackInterval;
        m_attackElapsed = 0.0f;
        m_hasShot = false;
    }

    m_position = m_characterController.Execute(m_moveSpeed, deltaTime);

    m_modelRender.SetPosition(Vector3(m_position.x, m_position.y + m_modelOffsetY, m_position.z));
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

// 頭の銃口（モデル座標 0, 902, 173）をワールド座標にする
Vector3 Enemy2::GetMuzzlePosition() const
{
    Vector3 local(0.0f, 902.0f * m_modelScale, 173.0f * m_modelScale);
    Quaternion rot = m_rotation;
    rot.Apply(local);
    return Vector3(m_position.x, m_position.y + m_modelOffsetY, m_position.z) + local;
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

    m_hpFontRender.SetPosition(m_hpFontPosition);
    m_hpFontRender.SetText(m_hpLabel);
    m_hpFontRender.Draw(rc);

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