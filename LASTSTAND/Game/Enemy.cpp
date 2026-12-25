#include "stdafx.h"
#include "HudLayout.h"
#include "Enemy.h"
#include "Player.h"
#include "CorpseBlock.h"
#include "SoundId.h"
#include "EffectId.h"
#include "SceneSound.h"
#include "Damage.h"
#include "HealItem.h"

namespace
{
    constexpr float ENEMY_RADIUS = 40.0f;    // 敵のカプセルの半径
    constexpr float RETREAT_SPEED = 130.0f;          // 後ろへ下がる速さ（後ろ歩きの足の動きに合わせた値）
    constexpr float KEEP_AWAY_DISTANCE = 1400.0f;   // プレイヤーが障害物のそばにいるとき、離れる距離（弾の届く1200より少し遠く）
    constexpr float PLAYER_RADIUS = 40.0f;   // プレイヤーのカプセルの半径
}

bool Enemy::Start()
{
    m_position = m_hasSpawnPosition ? m_spawnPosition : Vector3(3000.0f, 0.0f, 50.0f);
    m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

    // 接近する速さ（走りアニメーションの足の動きに合わせた値）
    m_moveSpeedValue = 260.0f;

    // プレイヤーを取得
    m_player = FindGO<Player>("player");

    //アニメーションクリップをロードする
    m_enemy1Clips[enAnimationClip_Idle].Load("Assets/animData/enemy1_idle.tka");
    m_enemy1Clips[enAnimationClip_Idle].SetLoopFlag(true);
    m_enemy1Clips[enAnimationClip_Walk].Load("Assets/animData/enemy1_run.tka");
    m_enemy1Clips[enAnimationClip_Walk].SetLoopFlag(true);
    m_enemy1Clips[enAnimationClip_Attack].Load("Assets/animData/enemy1_attack.tka");
    m_enemy1Clips[enAnimationClip_Attack].SetLoopFlag(false);
    m_enemy1Clips[enAnimationClip_Death].Load("Assets/animData/enemy1_death_inplace.tka");
    m_enemy1Clips[enAnimationClip_Death].SetLoopFlag(false);
    m_enemy1Clips[enAnimationClip_Hit].Load("Assets/animData/enemy1_hit.tka");
    m_enemy1Clips[enAnimationClip_Hit].SetLoopFlag(false);
    m_enemy1Clips[ENEMY1_WALK_BACK_CLIP].Load("Assets/animData/enemy1_walk_back.tka");
    m_enemy1Clips[ENEMY1_WALK_BACK_CLIP].SetLoopFlag(true);

    // 敵モデルを読み込む
    // レイトレの対象にしない（ゲームを始めた直後に、前の位置に薄く残るのを防ぐ）
    m_modelRender.SetRaytracingWorld(false);
    m_modelRender.Init("Assets/modelData/robot_start_TKM/robot_start.tkm", m_enemy1Clips, ENEMY1_WALK_BACK_CLIP + 1, enModelUpAxisY);
    m_modelRender.SetPosition(Vector3(m_position.x, m_position.y + 75.0f, m_position.z));
    m_modelRender.Update();

    // 当たり判定を初期化
    m_characterController.Init(40.0f, 70.0f, m_position);

    InitHpUi("Assets/sprite/hud_enemy.dds", 244.0f, Vector4(0.0f, 1.0f, 0.0f, 1.0f));

    return true;
}

void Enemy::InitHpUi(const char* labelPath, float labelWidth, const Vector4& barColor)
{
    // HPの文字
    m_hpLabelRender.Init(labelPath, labelWidth, HudLayout::HP_LABEL_HEIGHT);
    m_hpLabelRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpLabelRender.SetPosition(Vector3(HudLayout::ENEMY_LABEL_X, HudLayout::ENEMY_LABEL_Y, 0.0f));
    m_hpLabelRender.Update();

    // HPバーの背景
    m_hpBarBackRender.Init("Assets/sprite/white.dds", HudLayout::ENEMY_BAR_WIDTH, HudLayout::ENEMY_BAR_HEIGHT);
    m_hpBarBackRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarBackRender.SetPosition(Vector3(HudLayout::ENEMY_BAR_X, HudLayout::ENEMY_BAR_Y, 0.0f));
    m_hpBarBackRender.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 1.0f));

    // HPバー本体
    m_hpBarRender.Init("Assets/sprite/white.dds", HudLayout::ENEMY_BAR_WIDTH, HudLayout::ENEMY_BAR_HEIGHT);
    m_hpBarRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarRender.SetPosition(Vector3(HudLayout::ENEMY_BAR_X, HudLayout::ENEMY_BAR_Y, 0.0f));
    m_hpBarRender.SetMulColor(barColor);
}

void Enemy::Update()
{
    // HPバーの長さを更新
    float hpRate = (float)m_hp / m_maxHp;

    m_hpBarRender.SetScale(Vector3(hpRate, 1.0f, 1.0f));

    // HP残量に応じて色を変更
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

    // HPバーを更新
    m_hpBarBackRender.Update();
    m_hpBarRender.Update();

    // 死亡中は、死亡アニメーションだけ再生して、終わったら消す
    if (m_isDead)
    {
        // 倒れている間も、プレイヤーが体の中を通り抜けないようにする
        PushPlayerOutOfCorpse(m_player, m_position, ENEMY_RADIUS + PLAYER_RADIUS);

        m_deathTimer += 1.0f / 60.0f;

        // 倒れて地面に着く瞬間の音
        if (PassedTime(m_deathTimer, 1.0f / 60.0f, 1.35f))
        {
            PlaySE(SoundId::BODY_KNEE, SoundVolume::BODY_KNEE);
        }
        if (PassedTime(m_deathTimer, 1.0f / 60.0f, 2.85f))
        {
            PlaySE(SoundId::BODY_FALL_LIGHT, SoundVolume::BODY_FALL_LIGHT);
        }
        // 消える瞬間に爆発させる（エフェクトの立ち上がりの分だけ少し早めに出す）
        if (PassedTime(m_deathTimer, 1.0f / 60.0f, 4.6f - EffectId::EXPLOSION_LEAD_TIME))
        {
            // 敵の体に固定した位置に出す（敵の向きで回すので、プレイヤーの位置に関係しない）
            Vector3 offset(0.0f, EffectId::EXPLOSION_HEIGHT, EffectId::ENEMY1_EXPLOSION_SHIFT);
            m_rotation.Apply(offset);
            Vector3 explosionPosition = m_position + offset;
            PlayEffect(EffectId::ENEMY_EXPLOSION, explosionPosition);
            SceneSound::PlayEffect(SceneSound::enSound_EnemyExplosion);
        }
        PlayAnimation();
        m_modelRender.Update();
        if (m_deathTimer >= 4.6f)   // 死亡アニメーションの長さ
        {
            // 倒れ終わったら、確率で回復アイテムを落とす
            HealItem::TrySpawn(m_position, Damage::HEAL_DROP_PERCENT);
            DeleteGO(this);
        }
        return;
    }

    // プレイヤーがいなければ処理を終了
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

    // プレイヤーとの方向を計算
    Vector3 direction = m_player->position - m_position;
    direction.y = 0.0f;

    // 正規化する前に距離を計算
    float distance = direction.Length();

    // プレイヤーの方向を向く
    if (distance > 0.001f)
    {
        Vector3 normalizedDirection = direction;
        normalizedDirection.Normalize();

        Quaternion rotation;
        rotation.SetRotationYFromDirectionXZ(normalizedDirection);

        m_rotation = rotation;
        m_modelRender.SetRotation(rotation);
    }

    float detectionRange = 1500.0f;   // 追跡を始める距離
    float attackRange = 175.0f;    // 攻撃する距離
    float attackTime = 2.2f;      // 攻撃1回の長さ（秒）。アニメーションの終わりを少し短くして間隔を詰める
    float attackWait = 0.2f;      // 攻撃と攻撃の間の待ち時間（秒）
    float hitTime = 1.43f;        // 被弾アニメーションの長さ（秒）

    m_isWalkBack = false;

    // 間に車があって、回り込まないとプレイヤーに届かないか
    m_isPlayerInCover = ObstacleAvoider::CarBlocksPath(m_position, m_player->position, 50.0f);

    // 被弾アニメーションの経過時間
    if (m_isHit)
    {
        m_hitTimer += 1.0f / 60.0f;
        if (m_hitTimer >= hitTime)
        {
            m_isHit = false;
            m_hitTimer = 0.0f;
        }
    }

    if (m_isHit)
    {
        // 被弾中：その場で止まり、攻撃は中断する
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
        m_attackTimer = 0.0f;
        m_hasHit = false;
        m_animationState = enAnimationState_Hit;
    }
    else if (distance <= attackRange)
    {
        // 攻撃：止まって、攻撃と待機を繰り返す
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
        m_attackTimer += 1.0f / 60.0f;
        if (m_attackTimer >= attackTime + attackWait)
        {
            m_attackTimer = 0.0f;
            m_hasHit = false;      // 次の攻撃のために戻す
        }

        bool isAttacking = (m_attackTimer < attackTime);
        m_animationState = isAttacking ? enAnimationState_Attack : enAnimationState_Idle;

        // パンチが当たる瞬間（0.63〜0.77秒）に、1回だけダメージを与える
        if (isAttacking && !m_hasHit && m_attackTimer >= 0.63f && m_attackTimer <= 0.77f)
        {
            m_hasHit = true;
            OutputDebugStringA("Enemy punch hit!\n");
            m_player->TakeDamage(Damage::ENEMY1_PUNCH);
            PlaySE(SoundId::ENEMY_PUNCH_HIT, SoundVolume::ENEMY_PUNCH_HIT);
        }
    }
    else if (distance <= detectionRange && m_isPlayerInCover &&
        !ObstacleAvoider::IsNearObstacle(m_position, ENEMY_RADIUS + 60.0f, 6))
    {
        // 間に車があるときは、回り込まずに、離れる距離まで後ろへ下がる
        m_attackTimer = 0.0f;
        m_hasHit = false;
        if (distance < KEEP_AWAY_DISTANCE && distance > 0.001f)
        {
            Vector3 away = direction * (-1.0f);
            away.Normalize();
            m_moveSpeed = m_avoider.Steer(m_position, away, ENEMY_RADIUS, 400.0f) * RETREAT_SPEED;
            m_animationState = enAnimationState_Walk;
            m_isWalkBack = true;   // プレイヤーの方を向いたまま、後ろへ歩く
        }
        else
        {
            m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
            m_animationState = enAnimationState_Idle;
        }
    }
    else if (distance <= detectionRange)
    {
        // 追跡
        m_attackTimer = 0.0f;
        m_hasHit = false;
        direction.Normalize();
        m_moveSpeed = m_avoider.Steer(m_position, direction, ENEMY_RADIUS, distance - 100.0f) * m_moveSpeedValue;
        m_animationState = enAnimationState_Walk;
    }
    else
    {
        // 待機
        m_attackTimer = 0.0f;
        m_hasHit = false;
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
        m_animationState = enAnimationState_Idle;
    }

    const Vector3 prevPosition = m_position;
    m_position = m_characterController.Execute(m_moveSpeed, 1.0f / 60.0f);
    m_avoider.Update(prevPosition, m_position, m_moveSpeed, m_animationState == enAnimationState_Walk, 1.0f / 60.0f);

    Vector3 modelPosition = m_position;
    modelPosition.y += 75.0f;

    m_modelRender.SetPosition(modelPosition);

    // 歩いているとき、足が地面に着く瞬間に足音を鳴らす
    UpdateEnemyFootstep(m_footState, m_footTimer, (int)m_animationState,
        m_animationState == enAnimationState_Walk, distance,
        1.033f, 0.23f, 0.76f,
        SoundId::ENEMY1_STEP_FIRST, SoundVolume::ENEMY1_STEP, 1500.0f);

    // 後ろへ下がっているときは、後ろ歩きのアニメーションにする
    if (m_isWalkBack)
    {
        if (!m_isWalkBackPlaying)
        {
            m_modelRender.PlayAnimation(ENEMY1_WALK_BACK_CLIP, 0.1f);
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

void Enemy::PlayAnimation()
{
    // アニメーション状態が変わっていなければ再生しない
    if (m_animationState == m_previousAnimationState)
    {
        return;
    }

    switch (m_animationState)
    {
    case enAnimationState_Idle:
        m_modelRender.PlayAnimation(enAnimationClip_Idle);
        break;

    case enAnimationState_Walk:
        m_modelRender.PlayAnimation(enAnimationClip_Walk);
        break;

    case enAnimationState_Attack:
        m_modelRender.PlayAnimation(enAnimationClip_Attack);
        break;

    case enAnimationState_Death:
        m_modelRender.PlayAnimation(enAnimationClip_Death);
        break;

    case enAnimationState_Hit:
        m_modelRender.PlayAnimation(enAnimationClip_Hit);
        break;
    }

    m_previousAnimationState = m_animationState;
}

void Enemy::Render(RenderContext& rc)
{
    m_modelRender.Draw(rc);

    // HPの文字
    m_hpLabelRender.Draw(rc);

    // HPバーを描画
    m_hpBarBackRender.Draw(rc);
    m_hpBarRender.Draw(rc);
}

void Enemy::TakeDamage(int damage)
{
    // すでに倒されていたら処理しない
    if (m_hp <= 0)
    {
        return;
    }

    // HPを減らす
    m_hp -= damage;

    // HPが0以下になったら
    if (m_hp <= 0)
    {
        m_hp = 0;

        // 敵撃破SEを再生
        PlaySE(SoundId::ENEMY_DEAD, SoundVolume::EXISTING);

        // 死亡アニメーションを始める
        m_isDead = true;
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
        m_animationState = enAnimationState_Death;
        return;
    }

    // 被弾アニメーションを始める（再生中は連続で入らない）
    // 弾が当たってもたまにしかひるまない（確率はここで調整）
    const int HIT_REACT_PERCENT = 25;

    if (!m_isHit && (rand() % 100) < HIT_REACT_PERCENT)
    {
        m_isHit = true;
        m_hitTimer = 0.0f;
    }
}