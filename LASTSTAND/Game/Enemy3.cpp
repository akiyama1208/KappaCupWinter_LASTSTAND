#include "stdafx.h"
#include "HudLayout.h"
#include "Enemy3.h"
#include "JumpRangeMarker.h"
#include "Player.h"
#include "CorpseBlock.h"
#include "Damage.h"
#include "HealItem.h"
#include "SoundId.h"
#include "EffectId.h"
#include "SceneSound.h"

namespace
{
    constexpr float PLAYER_RADIUS = 40.0f;   // プレイヤーのカプセルの半径
    constexpr float ENEMY_RADIUS = 125.0f;   // 敵のカプセルの半径
    constexpr float KEEP_AWAY_DISTANCE = 1400.0f;   // プレイヤーが障害物のそばにいるとき、離れる距離（弾の届く1200より少し遠く）
    constexpr float LAND_STOP_GAP = 230.0f;      // プレイヤーの手前で止まる距離（敵の半径+プレイヤーの半径+余裕）
    constexpr float LAND_SEARCH_STEP = 100.0f;   // 着地点を手前にずらす幅
    constexpr float DETOUR_GIVE_UP_TIME = 0.8f;   // 回り込みをあきらめて攻撃するまでの時間（秒）
    // enemy3_attack.tka のタイミング（秒）
    constexpr float JUMP_TAKEOFF_TIME = 0.93f;   // 床を蹴る
    constexpr float JUMP_LAND_TIME = 2.37f;      // 着地
    constexpr float JUMP_END_TIME = 4.6f;        // アニメーション終了
    constexpr float CLIMB_LIMIT_HEIGHT = 60.0f;  // 地面からこれ以上高い場所には乗れない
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
    InitHpUi("Assets/sprite/hud_enemy.dds", 244.0f, Vector4(0.0f, 1.0f, 0.0f, 1.0f));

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
    m_enemy3Clips[enAnimationClip_Idle].Load("Assets/animData/enemy3_idle.tka");
    m_enemy3Clips[enAnimationClip_Idle].SetLoopFlag(true);
    m_enemy3Clips[enAnimationClip_Walk].Load("Assets/animData/enemy3_walk.tka");
    m_enemy3Clips[enAnimationClip_Walk].SetLoopFlag(true);
    m_enemy3Clips[enAnimationClip_Attack].Load("Assets/animData/enemy3_attack.tka");
    m_enemy3Clips[enAnimationClip_Attack].SetLoopFlag(false);
    m_enemy3Clips[enAnimationClip_Death].Load("Assets/animData/enemy3_death_inplace.tka");
    m_enemy3Clips[enAnimationClip_Death].SetLoopFlag(false);
    m_enemy3Clips[enAnimationClip_Hit].Load("Assets/animData/enemy3_hit.tka");
    m_enemy3Clips[enAnimationClip_Hit].SetLoopFlag(false);
    m_enemy3Clips[WALK_BACK_CLIP].Load("Assets/animData/enemy3_walk_back.tka");
    m_enemy3Clips[WALK_BACK_CLIP].SetLoopFlag(true);

    // モデル
    // レイトレの対象にしない（ゲームを始めた直後に、前の位置に薄く残るのを防ぐ）
    m_modelRender.SetRaytracingWorld(false);
    m_modelRender.Init("Assets/modelData/piston_mech_bruiser_LOD/piston_mech_bruiser_20k.tkm",
        m_enemy3Clips, WALK_BACK_CLIP + 1, enModelUpAxisY);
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
        // 倒れている間も、プレイヤーが体の中を通り抜けないようにする
        PushPlayerOutOfCorpse(m_player, m_position, ENEMY_RADIUS + PLAYER_RADIUS);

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
            SceneSound::PlayEffect(SceneSound::enSound_EnemyExplosion);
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

    // プレイヤーがゲームオーバーなら、攻撃や移動はやめる。いまのアニメーションは最後まで再生する
    if (m_player->IsGameOver())
    {
        if (m_animationState == enAnimationState_Walk)
        {
            m_animationState = enAnimationState_Idle;
            PlayAnimation();
        }
        m_modelRender.Update();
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

    m_isWalkBack = false;

    // 間に車があって、回り込まないとプレイヤーに届かないか
    if (m_player != nullptr)
    {
        m_isPlayerCovered = ObstacleAvoider::CarBlocksPath(m_position, m_player->position, 50.0f);
    }

    if (m_jumpPhase != enJumpPhase_None)
    {
        // ジャンプ攻撃中は被弾でひるまない
        m_isHit = false;
        m_hitTimer = 0.0f;

        UpdateJump();
        ShowLandingRange();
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
        else if (m_isPlayerCovered && !ObstacleAvoider::IsNearObstacle(m_position, ENEMY_RADIUS + 60.0f, 6))
        {
            // プレイヤーが車やドラム缶のそばにいるときは、回り込まずに、弾が届かない距離まで後ろへ下がる
            if (distance < KEEP_AWAY_DISTANCE && distance > 0.001f)
            {
                Vector3 away = direction * (-1.0f);
                away.Normalize();
                m_moveSpeed = m_avoider.Steer(m_position, away, ENEMY_RADIUS, 400.0f) * m_moveSpeedValue;
                m_animationState = enAnimationState_Walk;
                m_isWalkBack = true;   // プレイヤーの方を向いたまま、後ろへ歩く
            }
            else
            {
                m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
                m_animationState = enAnimationState_Idle;
            }
        }
        else if (m_jumpCooldown <= 0.0f &&
            distance >= m_jumpMinRange &&
            distance <= m_jumpStartRange &&
            // 障害物をよけている間は攻撃しない。ただし、2秒以上よけても抜けられないときは攻撃する
            ((!m_avoider.IsBlocked() &&
                ObstacleAvoider::HasClearPath(m_position, m_player->position, ENEMY_RADIUS)) ||
                m_avoider.DetourTime() > DETOUR_GIVE_UP_TIME))
        {
            StartJump();
            UpdateJump();
        }
        else if (distance > m_stopDistance ||
            !ObstacleAvoider::HasClearPath(m_position, m_player->position, ENEMY_RADIUS))
        {
            // 通常追跡（間に障害物があるときは、近くても回り込む）
            direction.Normalize();
            m_moveSpeed = m_avoider.Steer(m_position, direction, ENEMY_RADIUS, distance - 150.0f) * m_moveSpeedValue;
            m_animationState = enAnimationState_Walk;
        }
        else
        {
            m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
            m_animationState = enAnimationState_Idle;
        }
    }

    const Vector3 prevPosition = m_position;

    // ジャンプで飛んでいる間は、障害物にぶつからずに飛び越える（位置を直接動かす）
    if (m_jumpPhase == enJumpPhase_Air)
    {
        Vector3 flyPosition = m_position;
        flyPosition.x += m_moveSpeed.x * deltaTime;
        flyPosition.z += m_moveSpeed.z * deltaTime;
        m_characterController.SetPosition(flyPosition);
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
    }

    m_position = m_characterController.Execute(m_moveSpeed, deltaTime);

    // 障害物の上に乗ってしまったら、乗る前の位置に戻す（ジャンプで乗り上げ防止）
    const float groundY = m_hasSpawnPosition ? m_spawnPosition.y : 0.0f;
    if (m_position.y > groundY + CLIMB_LIMIT_HEIGHT)
    {
        m_position = prevPosition;
        m_characterController.SetPosition(prevPosition);
    }

    // 歩いているのに進めないときは、横へよける
    m_avoider.Update(prevPosition, m_position, m_moveSpeed,
        m_jumpPhase == enJumpPhase_None && m_animationState == enAnimationState_Walk, deltaTime);

    Vector3 modelPosition = m_position;
    modelPosition.y += 100.0f;

    m_modelRender.SetPosition(modelPosition);

    // 歩いているとき、足が地面に着く瞬間に足音を鳴らす
    UpdateEnemyFootstep(m_footState, m_footTimer, (int)m_animationState,
        m_animationState == enAnimationState_Walk, distance,
        2.033f, 0.60f, 1.62f,
        SoundId::ENEMY3_STEP_FIRST, SoundVolume::ENEMY3_STEP, 2500.0f);

    // 後ろへ下がっているときは、後ろ歩きのアニメーションにする
    if (m_isWalkBack)
    {
        if (!m_isWalkBackPlaying)
        {
            m_modelRender.PlayAnimation(WALK_BACK_CLIP);
            m_isWalkBackPlaying = true;
        }
    }
    else
    {
        if (m_isWalkBackPlaying)
        {
            m_isWalkBackPlaying = false;
            m_previousAnimationState = enAnimationState_Death;   // 次の再生を必ず行う
        }
        PlayAnimation();
    }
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

// 着地する場所を、地面に赤い輪で見せる
void Enemy3::ShowLandingRange()
{
    Vector3 landing = m_position;

    if (m_jumpPhase == enJumpPhase_Windup)
    {
        // 飛ぶ前：いまのプレイヤーの位置を目指す（飛び立つ瞬間に決まる）
        Vector3 toPlayer = m_player->position - m_position;
        toPlayer.y = 0.0f;
        const float distance = toPlayer.Length();
        if (distance < 0.001f)
        {
            return;
        }
        toPlayer.Normalize();

        float jumpDistance = distance;
        if (jumpDistance > m_jumpMaxDistance)
        {
            jumpDistance = m_jumpMaxDistance;
        }
        jumpDistance -= LAND_STOP_GAP;
        if (jumpDistance < 0.0f)
        {
            jumpDistance = 0.0f;
        }
        landing = m_position + toPlayer * jumpDistance;
    }
    else if (m_jumpPhase == enJumpPhase_Air)
    {
        // 飛んでいる間：着地までに進む分
        landing = m_position + m_jumpDirection * (m_jumpSpeed * (JUMP_LAND_TIME - m_jumpTimer));
    }
    else
    {
        return;
    }

    // 着地に近づくほど濃くする
    float strength = 0.35f + 0.65f * (m_jumpTimer / JUMP_LAND_TIME);
    if (strength > 1.0f)
    {
        strength = 1.0f;
    }
    landing.y = m_hasSpawnPosition ? m_spawnPosition.y : 0.0f;
    JumpRangeMarker::Show(landing, m_landRadius, strength);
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

            // プレイヤーに重ならないように、手前に着地する（ダメージの範囲には届く）
            jumpDistance -= LAND_STOP_GAP;
            if (jumpDistance < 0.0f)
            {
                jumpDistance = 0.0f;
            }

            // 障害物は飛び越える。ただし、着地する場所が障害物の中にならないように、手前にずらす
            while (jumpDistance > 0.0f &&
                !ObstacleAvoider::IsSpotClear(m_position + direction * jumpDistance, ENEMY_RADIUS))
            {
                jumpDistance -= LAND_SEARCH_STEP;
            }
            if (jumpDistance < 0.0f)
            {
                jumpDistance = 0.0f;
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