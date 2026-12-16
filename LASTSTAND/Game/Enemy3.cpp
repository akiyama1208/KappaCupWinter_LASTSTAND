#include "stdafx.h"
#include "Enemy3.h"
#include "Player.h"
#include "Damage.h"
#include "HealItem.h"
#include "SoundId.h"
#include "EffectId.h"

namespace
{
    // enemy3_attack.tka のタイミング（秒）
    constexpr float JUMP_TAKEOFF_TIME = 0.93f;   // 床を蹴る
    constexpr float JUMP_LAND_TIME = 2.37f;      // 着地
    constexpr float JUMP_END_TIME = 4.6f;        // アニメーション終了
    constexpr float JUMP_HEIGHT = 200.0f;        // ジャンプの高さ（アニメーションに合わせた値）

    constexpr float DEATH_TIME = 8.4f;           // 死亡アニメーションの長さ
    constexpr float HIT_TIME = 1.43f;            // 被弾アニメーションの長さ
}

bool Enemy3::Start()
{
    // HP
    m_hp = 200;
    m_landDamage = Damage::ENEMY3_LAND;
    m_maxHp = 200;

    // HP表示
    m_hpLabel = L"ENEMY HP";
    m_hpFontPosition = Vector3(-250.0f, 500.0f, 0.0f);

    // HPバー背景
    m_hpBarBackRender.Init("Assets/sprite/white.dds", 200.0f, 15.0f);
    m_hpBarBackRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarBackRender.SetPosition(Vector3(-50.0f, 480.0f, 0.0f));
    m_hpBarBackRender.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 1.0f));

    // HPバー本体
    m_hpBarRender.Init("Assets/sprite/white.dds", 200.0f, 15.0f);
    m_hpBarRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarRender.SetPosition(Vector3(-50.0f, 480.0f, 0.0f));
    m_hpBarRender.SetMulColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));

    // 初期位置
    m_position = m_hasSpawnPosition ? m_spawnPosition : Vector3(10000.0f, 0.0f, 50.0f);
    m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

    // 通常移動速度
    m_moveSpeedValue = 250.0f;

    // ジャンプ攻撃の間の待ち時間（短くするほど攻撃が増える）
    m_jumpInterval = 0.8f;

    // プレイヤーを取得
    m_player = FindGO<Player>("player");

    // アニメーションクリップ
    m_animationClips[enAnimationClip_Idle].Load("Assets/animData/enemy3_idle.tka");
    m_animationClips[enAnimationClip_Idle].SetLoopFlag(true);
    m_animationClips[enAnimationClip_Walk].Load("Assets/animData/enemy3_walk.tka");
    m_animationClips[enAnimationClip_Walk].SetLoopFlag(true);
    m_animationClips[enAnimationClip_Attack].Load("Assets/animData/enemy3_attack.tka");
    m_animationClips[enAnimationClip_Attack].SetLoopFlag(false);
    m_animationClips[enAnimationClip_Death].Load("Assets/animData/enemy3_death.tka");
    m_animationClips[enAnimationClip_Death].SetLoopFlag(false);
    m_animationClips[enAnimationClip_Hit].Load("Assets/animData/enemy3_hit.tka");
    m_animationClips[enAnimationClip_Hit].SetLoopFlag(false);

    // モデル
    m_modelRender.Init("Assets/modelData/piston_mech_bruiser_LOD/piston_mech_bruiser_20k.tkm",
        m_animationClips, enAnimationClip_Num, enModelUpAxisY);
    m_modelRender.SetPosition(Vector3(m_position.x, m_position.y + 100.0f, m_position.z));
    m_modelRender.Update();

    // 当たり判定
    m_characterController.Init(125.0f, 200.0f, m_position);

    return true;
}

void Enemy3::Update()
{
    const float deltaTime = 1.0f / 60.0f;

    // HPバー更新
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

    // 倒されたら死亡アニメーションを再生して、終わったら消す
    if (m_isDead)
    {
        m_deathTimer += deltaTime;

        // 膝をついたときと、倒れ込んだときの音
        if (PassedTime(m_deathTimer, deltaTime, 4.6f))
        {
            PlaySE(SoundId::BODY_KNEE, SoundVolume::BODY_KNEE);
        }
        if (PassedTime(m_deathTimer, deltaTime, 5.8f))
        {
            PlaySE(SoundId::BODY_FALL_HEAVY, SoundVolume::BODY_FALL_HEAVY);
        }
        // 消える瞬間に爆発させる（エフェクトの立ち上がりの分だけ少し早めに出す）
        if (PassedTime(m_deathTimer, deltaTime, DEATH_TIME - EffectId::EXPLOSION_LEAD_TIME))
        {
            PlayEffect(EffectId::ENEMY_EXPLOSION, Vector3(m_position.x, m_position.y + EffectId::EXPLOSION_HEIGHT, m_position.z), 1.5f);
        }
        PlayAnimation();
        m_modelRender.Update();

        if (m_deathTimer >= DEATH_TIME)
        {
            // 倒れ終わったら、確率で回復アイテムを落とす
            HealItem::TrySpawn(m_position, Damage::HEAL_DROP_PERCENT_ENEMY3);
            DeleteGO(this);
        }
        return;
    }

    if (m_player == nullptr)
    {
        return;
    }

    if (m_player->IsGameOver())
    {
        return;
    }

    // プレイヤーへの方向と距離
    Vector3 direction = m_player->position - m_position;
    direction.y = 0.0f;

    float distance = direction.Length();

    // プレイヤーの方向を向く（空中では向きを変えない）
    if (m_jumpPhase != enJumpPhase_Air && distance > 0.001f)
    {
        Vector3 normalizedDirection = direction;
        normalizedDirection.Normalize();

        Quaternion rotation;
        rotation.SetRotationYFromDirectionXZ(normalizedDirection);

        m_modelRender.SetRotation(rotation);
    }

    if (m_jumpPhase != enJumpPhase_None)
    {
        // ジャンプ攻撃中は被弾でひるまない
        m_isHit = false;
        m_hitTimer = 0.0f;

        UpdateJump();
    }
    else
    {
        // 被弾アニメーションの経過時間
        if (m_isHit)
        {
            m_hitTimer += deltaTime;
            if (m_hitTimer >= HIT_TIME)
            {
                m_isHit = false;
                m_hitTimer = 0.0f;
            }
        }

        m_jumpCooldown -= deltaTime;

        if (m_isHit)
        {
            // 被弾中：その場で止まる
            m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
            m_animationState = enAnimationState_Hit;
        }
        else if (m_jumpCooldown <= 0.0f &&
            distance >= m_jumpMinRange &&
            distance <= m_jumpStartRange)
        {
            StartJump();
            UpdateJump();
        }
        else if (distance > m_stopDistance)
        {
            // 通常追跡
            direction.Normalize();
            m_moveSpeed = direction * m_moveSpeedValue;
            m_animationState = enAnimationState_Walk;
        }
        else
        {
            m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
            m_animationState = enAnimationState_Idle;
        }
    }

    m_position = m_characterController.Execute(m_moveSpeed, deltaTime);

    Vector3 modelPosition = m_position;
    modelPosition.y += 100.0f;

    m_modelRender.SetPosition(modelPosition);

    // 歩いているとき、足が地面に着く瞬間に足音を鳴らす
    UpdateEnemyFootstep(m_footState, m_footTimer, (int)m_animationState,
        m_animationState == enAnimationState_Walk, distance,
        2.033f, 0.60f, 1.62f,
        SoundId::ENEMY3_STEP_FIRST, SoundVolume::ENEMY3_STEP, 2500.0f);

    PlayAnimation();
    m_modelRender.Update();
}

// ジャンプ攻撃を始める
void Enemy3::StartJump()
{
    m_jumpPhase = enJumpPhase_Windup;
    m_jumpTimer = 0.0f;
    m_hasLandDamage = false;

    m_isHit = false;
    m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

    // 攻撃アニメーションを最初から再生する
    m_animationState = enAnimationState_Attack;
    m_previousAnimationState = enAnimationState_Death;
}

// ジャンプ攻撃の更新
void Enemy3::UpdateJump()
{
    const float deltaTime = 1.0f / 60.0f;

    m_animationState = enAnimationState_Attack;
    m_jumpTimer += deltaTime;

    if (m_jumpPhase == enJumpPhase_Windup)
    {
        // しゃがんで溜める
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

        if (m_jumpTimer >= JUMP_TAKEOFF_TIME)
        {
            // 飛び立つ瞬間のプレイヤーの位置へ向かう
            Vector3 direction = m_player->position - m_position;
            direction.y = 0.0f;

            float distance = direction.Length();

            if (distance > 0.001f)
            {
                direction.Normalize();
            }

            float jumpDistance = distance;
            if (jumpDistance > m_jumpMaxDistance)
            {
                jumpDistance = m_jumpMaxDistance;
            }

            m_jumpDirection = direction;
            m_jumpSpeed = jumpDistance / (JUMP_LAND_TIME - JUMP_TAKEOFF_TIME);

            m_jumpPhase = enJumpPhase_Air;

            // 踏み切りの音
            PlaySE(SoundId::JUMP_TAKEOFF, SoundVolume::JUMP_TAKEOFF);
        }
    }
    else if (m_jumpPhase == enJumpPhase_Air)
    {
        // 空中：プレイヤーへ向かって水平に飛ぶ
        m_moveSpeed = m_jumpDirection * m_jumpSpeed;

        if (m_jumpTimer >= JUMP_LAND_TIME)
        {
            // 着地
            m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
            m_jumpPhase = enJumpPhase_Recover;

            // 着地音（当たったかどうかに関係なく鳴らす）
            PlaySE(SoundId::JUMP_LANDING, SoundVolume::JUMP_LANDING);

            // 着地の瞬間に範囲内にいたらダメージ
            if (!m_hasLandDamage)
            {
                Vector3 toPlayer = m_player->position - m_position;
                toPlayer.y = 0.0f;

                if (toPlayer.Length() <= m_landRadius)
                {
                    m_player->TakeDamage(m_landDamage, 1.0f, true);
                }

                m_hasLandDamage = true;
            }
        }
    }
    else
    {
        // 着地後の硬直
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

        if (m_jumpTimer >= JUMP_END_TIME)
        {
            m_jumpPhase = enJumpPhase_None;
            m_jumpTimer = 0.0f;
            m_jumpCooldown = m_jumpInterval;
            m_animationState = enAnimationState_Idle;
        }
    }
}

// ジャンプ攻撃中の腰の高さ（待機との差）。0.25秒ごとの値
float Enemy3::GetJumpHeight() const
{
    if (m_jumpPhase == enJumpPhase_None)
    {
        return 0.0f;
    }

    static const float table[] = {
        0.0f, 1.0f, -13.0f, -34.0f, 40.0f, 145.0f, 202.0f, 195.0f, 139.0f, 41.0f,
        -48.0f, -40.0f, -28.0f, -29.0f, -34.0f, -28.0f, -8.0f, 7.0f, 2.0f
    };
    const int count = sizeof(table) / sizeof(table[0]);

    float position = m_jumpTimer / 0.25f;
    if (position <= 0.0f)
    {
        return table[0];
    }
    if (position >= count - 1)
    {
        return table[count - 1];
    }

    int index = (int)position;
    float rate = position - index;
    return table[index] + (table[index + 1] - table[index]) * rate;
}

// 弾の当たり判定の中心
Vector3 Enemy3::GetHitCenter() const
{
    Vector3 center = m_position;
    center.y += 50.0f + GetJumpHeight();
    return center;
}