#include "stdafx.h"
#include "Boss.h"
#include "Player.h"
#include "Damage.h"
#include "EnemyBulletPool.h"
#include "SoundId.h"
#include "EffectId.h"

bool Boss::Start()
{
    // HP
    m_hp = 500;
    m_maxHp = 500;
    m_lastHp = m_hp;

    // HP表示
    m_slamDamage = Damage::BOSS_SLAM;
    m_hpLabel = L"BOSS HP";
    m_hpFontPosition = Vector3(-250.0f, 450.0f, 0.0f);

    // HPバー背景
    m_hpBarBackRender.Init("Assets/sprite/white.dds", 300.0f, 20.0f);
    m_hpBarBackRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarBackRender.SetPosition(Vector3(-30.0f, 430.0f, 0.0f));
    m_hpBarBackRender.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 1.0f));

    // HPバー本体
    m_hpBarRender.Init("Assets/sprite/white.dds", 300.0f, 20.0f);
    m_hpBarRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarRender.SetPosition(Vector3(-30.0f, 430.0f, 0.0f));
    m_hpBarRender.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, 1.0f));

    // 初期位置
    m_position = Vector3(15600.0f, 0.0f, 50.0f);
    m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

    // 通常移動速度（歩きのアニメーションで足が滑らない速さ）
    m_moveSpeedValue = 147.0f;

    // プレイヤー取得
    m_player = FindGO<Player>("player");

    // 敵弾プール取得
    m_enemyBulletPool =
        FindGO<EnemyBulletPool>("enemyBulletPool");

    // アニメーションクリップをロードする
    m_bossClips[enBossClip_Idle].Load("Assets/animData/boss_idle.tka");
    m_bossClips[enBossClip_Idle].SetLoopFlag(true);
    m_bossClips[enBossClip_Walk].Load("Assets/animData/boss_walk.tka");
    m_bossClips[enBossClip_Walk].SetLoopFlag(true);
    m_bossClips[enBossClip_WalkBack].Load("Assets/animData/boss_walk_back.tka");
    m_bossClips[enBossClip_WalkBack].SetLoopFlag(true);
    m_bossClips[enBossClip_Attack].Load("Assets/animData/boss_attack.tka");
    m_bossClips[enBossClip_Attack].SetLoopFlag(false);
    m_bossClips[enBossClip_Barrage].Load("Assets/animData/boss_barrage.tka");
    m_bossClips[enBossClip_Barrage].SetLoopFlag(false);
    m_bossClips[enBossClip_Slam].Load("Assets/animData/boss_slam.tka");
    m_bossClips[enBossClip_Slam].SetLoopFlag(false);
    m_bossClips[enBossClip_Hit].Load("Assets/animData/boss_hit.tka");
    m_bossClips[enBossClip_Hit].SetLoopFlag(false);
    m_bossClips[enBossClip_Death].Load("Assets/animData/boss_death.tka");
    m_bossClips[enBossClip_Death].SetLoopFlag(false);

    // モデル（このモデルはY軸が上）
    m_modelRender.Init("Assets/modelData/boss/BossMech.tkm",
        m_bossClips, enBossClip_Num, enModelUpAxisY);
    m_modelRender.SetPosition(m_position);
    m_modelRender.Update();

    // 当たり判定
    m_characterController.Init(125.0f, 200.0f, m_position);

    return true;
}

void Boss::Update()
{
    if (m_player == nullptr)
    {
        return;
    }

    if (m_player->IsGameOver())
    {
        return;
    }

    const float deltaTime = 1.0f / 60.0f;

    if (m_isDead)
    {
        // 死亡中：動かず、死亡アニメーションを再生して、終わったら消す
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
        m_bossState = enBossClip_Death;

        // 倒された瞬間に撃破SEを1回だけ鳴らす
        if (m_deathTimer <= 0.0f)
        {
            PlaySE(SoundId::BOSS_DEATH, SoundVolume::BOSS_DEATH);
        }

        m_deathTimer += deltaTime;

        // 膝をついたときと、倒れ込んだときの音
        if (PassedTime(m_deathTimer, deltaTime, 4.4f))
        {
            PlaySE(SoundId::BODY_KNEE, SoundVolume::BODY_KNEE);
        }
        if (PassedTime(m_deathTimer, deltaTime, 5.8f))
        {
            PlaySE(SoundId::BODY_FALL_HEAVY, SoundVolume::BODY_FALL_HEAVY);
        }
        // 死亡演出（boss_death.efk があれば、それを使う。なければ、消える瞬間に爆発）
        if (IsEffectRegistered(EffectId::BOSS_DEATH))
        {
            if (PassedTime(m_deathTimer, deltaTime, m_deathDuration - EffectId::BOSS_DEATH_START_BEFORE_END))
            {
                // 倒れた体の位置に合わせて、プレイヤー側にずらす
                Vector3 deathEffectPosition = Vector3(m_position.x, m_position.y + EffectId::BOSS_DEATH_HEIGHT, m_position.z);
                Vector3 toPlayerDir = m_player->position - m_position;
                toPlayerDir.y = 0.0f;
                if (toPlayerDir.Length() > 0.001f)
                {
                    toPlayerDir.Normalize();
                    deathEffectPosition += toPlayerDir * EffectId::BOSS_DEATH_SHIFT;
                }
                PlayEffectForTime(EffectId::BOSS_DEATH, deathEffectPosition, EffectId::BOSS_DEATH_PLAY_TIME);
            }
            // 画面全体を白くする（クリア画面に切り替わるまで）
            if (PassedTime(m_deathTimer, deltaTime, m_deathDuration - EffectId::BOSS_FLASH_START_BEFORE_END))
            {
                ScreenFlash* flash = NewGO<ScreenFlash>(10);
                flash->Init(EffectId::BOSS_FLASH_FADE_IN, EffectId::BOSS_FLASH_TOTAL_TIME, EffectId::BOSS_FLASH_MAX_ALPHA);
            }
        }
        else if (PassedTime(m_deathTimer, deltaTime, m_deathDuration - EffectId::EXPLOSION_LEAD_TIME))
        {
            PlayEffect(EffectId::ENEMY_EXPLOSION, Vector3(m_position.x, m_position.y + EffectId::EXPLOSION_HEIGHT, m_position.z), 3.0f);
        }
        if (m_deathTimer >= m_deathDuration)
        {
            DeleteGO(this);
            return;
        }
    }
    else
    {
        CheckStagger();

        if (m_isStaggering)
        {
            // よろめき中：動かない
            m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
            m_bossState = enBossClip_Hit;
            m_staggerTimer += deltaTime;
            if (m_staggerTimer >= m_staggerDuration)
            {
                m_isStaggering = false;
            }
        }
        else
        {
            // 移動
            Move();
        }
    }

    m_position = m_characterController.Execute(
        m_moveSpeed,
        1.0f / 60.0f
    );

    if (!m_isDead && !m_isStaggering)
    {
        // 攻撃
        Attack();

        // アニメーションの状態を決める
        if (m_attackType == enAttack_Normal)
        {
            m_bossState = enBossClip_Attack;
        }
        else if (m_attackType == enAttack_Barrage)
        {
            m_bossState = enBossClip_Barrage;
        }
        else if (m_attackType == enAttack_Slam)
        {
            m_bossState = enBossClip_Slam;
        }
        else if (m_moveSpeed.Length() > 1.0f)
        {
            // プレイヤーから離れる向きに動いているときは、後ろ歩きのアニメーション
            Vector3 toPlayer = m_player->position - m_position;
            toPlayer.y = 0.0f;

            if (m_moveSpeed.Dot(toPlayer) < 0.0f)
            {
                m_bossState = enBossClip_WalkBack;
            }
            else
            {
                m_bossState = enBossClip_Walk;
            }
        }
        else
        {
            m_bossState = enBossClip_Idle;
        }
    }

    // 歩いているとき、足が地面に着く瞬間に足音を鳴らす
    {
        Vector3 toPlayerFoot = m_player->position - m_position;
        toPlayerFoot.y = 0.0f;
        float footDistance = toPlayerFoot.Length();

        if (m_bossState == enBossClip_Walk)
        {
            UpdateEnemyFootstep(m_footState, m_footTimer, (int)m_bossState, true, footDistance,
                2.033f, 0.45f, 1.47f,
                SoundId::BOSS_STEP_FIRST, SoundVolume::BOSS_STEP, 3000.0f);
        }
        else if (m_bossState == enBossClip_WalkBack)
        {
            UpdateEnemyFootstep(m_footState, m_footTimer, (int)m_bossState, true, footDistance,
                1.4f, 0.30f, 1.00f,
                SoundId::BOSS_STEP_FIRST, SoundVolume::BOSS_STEP, 3000.0f);
        }
        else
        {
            m_footState = -1;
        }
    }

    // 状態が変わったときだけ、アニメーションを再生する
    if (m_bossState != m_prevBossState)
    {
        m_modelRender.PlayAnimation(m_bossState);
        m_prevBossState = m_bossState;
    }

    // モデル更新
    m_modelRender.SetPosition(m_position);
    m_modelRender.Update();

    UpdateHpBar();
}

void Boss::UpdateHpBar()
{
    float hpRate = (float)m_hp / m_maxHp;

    m_hpBarRender.SetScale(
        Vector3(hpRate, 1.0f, 1.0f)
    );

    if (hpRate > 0.5f)
    {
        m_hpBarRender.SetMulColor(Vector4(1.0f, 0.0f, 0.0f, 1.0f));
    }
    else if (hpRate > 0.25f)
    {
        m_hpBarRender.SetMulColor(Vector4(1.0f, 1.0f, 0.0f, 1.0f));
    }
    else if (hpRate > 0.0f)
    {
        m_hpBarRender.SetMulColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));
    }

    m_hpBarBackRender.Update();
    m_hpBarRender.Update();
}

void Boss::CheckStagger()
{
    const float deltaTime = 1.0f / 60.0f;

    if (m_hitCooldown > 0.0f)
    {
        m_hitCooldown -= deltaTime;
    }

    if (m_hp < m_lastHp && m_hp > 0)
    {
        // HPの区切りでの大きなひるみはなし。弾が当たったときの小さなひるみだけ
        if (!m_isStaggering && m_attackType == enAttack_None &&
            m_hitCooldown <= 0.0f)
        {
            // 弾が当たってもたまにしかひるまない（確率とひるむ長さ・間隔はここで調整）
            const int HIT_STAGGER_PERCENT = 5;
            const float HIT_STAGGER_TIME = 0.4f;
            const float HIT_STAGGER_COOLDOWN = 8.0f;

            if ((rand() % 100) < HIT_STAGGER_PERCENT)
            {
                StartStagger(HIT_STAGGER_TIME);
                m_hitCooldown = HIT_STAGGER_COOLDOWN;
            }
        }
    }
    m_lastHp = m_hp;
}

void Boss::StartStagger(float duration)
{
    m_isStaggering = true;
    m_staggerTimer = 0.0f;
    m_staggerDuration = duration;
    m_hitCooldown = 1.5f;
    m_prevBossState = enBossClip_Num;   // 同じ状態でも、必ず頭から再生し直す
}

// エリアの外へ出る向きの速度を止める
void Boss::LimitMoveToArea()
{
    const float deltaTime = 1.0f / 60.0f;

    Vector3 next = m_position + m_moveSpeed * deltaTime;

    if (next.x < m_areaMin.x && m_moveSpeed.x < 0.0f) m_moveSpeed.x = 0.0f;
    if (next.x > m_areaMax.x && m_moveSpeed.x > 0.0f) m_moveSpeed.x = 0.0f;
    if (next.z < m_areaMin.z && m_moveSpeed.z < 0.0f) m_moveSpeed.z = 0.0f;
    if (next.z > m_areaMax.z && m_moveSpeed.z > 0.0f) m_moveSpeed.z = 0.0f;
}

void Boss::Move()
{
    const float deltaTime = 1.0f / 60.0f;

    Vector3 direction = m_player->position - m_position;
    direction.y = 0.0f;

    float distance = direction.Length();

    // プレイヤーの方向を向く
    if (distance > 0.001f)
    {
        Vector3 normalizedDirection = direction;
        normalizedDirection.Normalize();

        Quaternion rotation;
        rotation.SetRotationYFromDirectionXZ(normalizedDirection);

        m_rotation = rotation;
        m_modelRender.SetRotation(m_rotation);
    }

    // 攻撃中：範囲攻撃の空中だけプレイヤーへ向かって移動し、それ以外は止まる
    if (m_attackType != enAttack_None)
    {
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

        if (m_attackType == enAttack_Slam &&
            m_attackElapsed >= m_slamTakeoffTime &&
            m_attackElapsed < m_slamImpactTime)
        {
            m_moveSpeed = m_slamDirection * m_slamSpeed;

            // エリアの外へは出ない
            LimitMoveToArea();
        }

        return;
    }

    if (distance < m_retreatDistance)
    {
        // プレイヤーが近いので、離れる向きへ下がる
        Vector3 away = m_position - m_player->position;
        away.y = 0.0f;

        if (away.Length() > 0.001f)
        {
            away.Normalize();
            m_moveSpeed = away * m_retreatSpeed;
        }
        else
        {
            m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
        }
    }
    else if (distance > m_retreatDistance + m_approachMargin)
    {
        // 通常追跡（後退距離の少し外側で止まる）
        direction.Normalize();
        m_moveSpeed = direction * m_moveSpeedValue;
    }
    else
    {
        // 後退距離のすぐ外側ではその場で待機
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
    }

    // エリアの外へは出ない
    LimitMoveToArea();
}

void Boss::Attack()
{
    const float deltaTime = 1.0f / 60.0f;

    Vector3 direction = m_player->position - m_position;
    direction.y = 0.0f;

    float distance = direction.Length();

    // HPが半分以下になったら、攻撃力を上げて攻撃の間隔を短くする
    if (!m_isEnraged && m_hp > 0 && m_hp * 2 <= m_maxHp)
    {
        m_isEnraged = true;
        m_damageRate = Damage::BOSS_ENRAGE_DAMAGE_RATE;
        m_intervalRate = Damage::BOSS_ENRAGE_INTERVAL_RATE;
        m_slamDamage = (int)(Damage::BOSS_SLAM * m_damageRate);
    }

    // 範囲攻撃のクールタイム
    m_slamCooldownTimer -= deltaTime;

    // 近距離攻撃
    if (distance < 300.0f)
    {
        m_meleeTimer += deltaTime;

        if (m_meleeTimer >= m_meleeInterval * m_intervalRate)
        {
            m_player->TakeDamage((int)(Damage::BOSS_MELEE * m_damageRate));
            PlaySE(SoundId::BOSS_MELEE, SoundVolume::BOSS_MELEE);
            m_meleeTimer = 0.0f;
        }
    }
    else
    {
        m_meleeTimer = 0.0f;
    }

    // 攻撃中は、その進行だけを行う
    if (m_attackType != enAttack_None)
    {
        UpdateAttack();
        return;
    }

    // プレイヤーが遠すぎるときは攻撃しない
    if (distance > m_attackRange)
    {
        m_shootTimer = 0.0f;
        return;
    }

    // 一定時間ごとに攻撃を選んで始める
    m_shootTimer += deltaTime;

    if (m_shootTimer >= m_attackInterval * m_intervalRate)
    {
        m_shootTimer = 0.0f;
        StartAttack(ChooseAttack(distance));
    }
}

// 距離と状況から、次の攻撃を選ぶ
Boss::EnAttackType Boss::ChooseAttack(float distance)
{
    // 近くにいて、クールタイムが終わっていれば範囲攻撃
    if (distance <= m_slamRange && m_slamCooldownTimer <= 0.0f)
    {
        return enAttack_Slam;
    }

    // それ以外は、通常射撃と連射を交互に出す
    m_attackCount++;

    if (m_attackCount % 2 == 0)
    {
        return enAttack_Barrage;
    }

    return enAttack_Normal;
}

// 攻撃を始める
void Boss::StartAttack(EnAttackType type)
{
    m_attackType = type;
    m_attackElapsed = 0.0f;
    m_shotIndex = 0;
    m_hasSlamHit = false;
    m_slamLaunched = false;
    m_prevBossState = enBossClip_Num;   // 同じアニメでも、必ず頭から再生し直す

    if (type == enAttack_Slam)
    {
        m_slamCooldownTimer = m_slamCooldown * m_intervalRate;
    }
}

// 攻撃の進行：決めたタイミングで弾や衝撃波を出す
void Boss::UpdateAttack()
{
    m_attackElapsed += 1.0f / 60.0f;

    if (m_attackType == enAttack_Normal)
    {
        // 通常射撃：1発（左右交互）
        if (m_shotIndex < 1 && m_attackElapsed >= m_normalShotTime)
        {
            FireShoulderGun(m_normalSideLeft, (int)(Damage::BOSS_NORMAL_SHOT * m_damageRate), 1.0f);
            m_normalSideLeft = !m_normalSideLeft;
            m_shotIndex++;
        }

        if (m_attackElapsed >= m_normalDuration)
        {
            m_attackType = enAttack_None;
        }
    }
    else if (m_attackType == enAttack_Barrage)
    {
        // 連射：左・右・左の順に3発
        while (m_shotIndex < 3 && m_attackElapsed >= m_shotTimes[m_shotIndex])
        {
            FireShoulderGun(m_shotIndex % 2 == 0, (int)(Damage::BOSS_BARRAGE_BULLET * m_damageRate), 0.0f);
            m_shotIndex++;
        }

        if (m_attackElapsed >= m_barrageDuration)
        {
            m_attackType = enAttack_None;
        }
    }
    else if (m_attackType == enAttack_Slam)
    {
        // 踏み切る瞬間に、プレイヤーの位置へ飛ぶ向きと速さを決める
        if (!m_slamLaunched && m_attackElapsed >= m_slamTakeoffTime)
        {
            m_slamLaunched = true;
            PlaySE(SoundId::JUMP_TAKEOFF, SoundVolume::JUMP_TAKEOFF);

            Vector3 toPlayer = m_player->position - m_position;
            toPlayer.y = 0.0f;

            float jumpDistance = toPlayer.Length() - m_slamStopDistance;

            if (jumpDistance < 0.0f) jumpDistance = 0.0f;
            if (jumpDistance > m_slamMaxDistance) jumpDistance = m_slamMaxDistance;

            if (toPlayer.Length() > 0.001f)
            {
                toPlayer.Normalize();
            }

            m_slamDirection = toPlayer;
            m_slamSpeed = jumpDistance / (m_slamImpactTime - m_slamTakeoffTime);
        }

        // 範囲攻撃：着地の瞬間に、周囲のプレイヤーへ1回だけダメージ
        if (!m_hasSlamHit && m_attackElapsed >= m_slamImpactTime)
        {
            m_hasSlamHit = true;
            PlaySE(SoundId::JUMP_LANDING, SoundVolume::JUMP_LANDING);

            Vector3 toPlayer = m_player->position - m_position;
            toPlayer.y = 0.0f;

            if (toPlayer.Length() <= m_slamRadius)
            {
                m_player->TakeDamage(m_slamDamage, 1.0f, true);
            }
        }

        if (m_attackElapsed >= m_slamDuration)
        {
            m_attackType = enAttack_None;
        }
    }
}

// 肩の銃口から弾を1発出す
void Boss::FireShoulderGun(bool isLeft, int damage, float invincibleTime)
{
    if (m_enemyBulletPool == nullptr)
    {
        return;
    }

    // 銃口の位置：モデル座標の位置を、ボスの向きで回してから、位置に足す
    Vector3 offset = isLeft ? m_muzzleLeft : m_muzzleRight;
    m_rotation.Apply(offset);
    Vector3 bulletPosition = m_position + offset;

    // プレイヤーへ向けて撃つ
    Vector3 target = m_player->position;
    target.y += EffectId::PLAYER_AIM_HEIGHT;   // 足元ではなく、体のあたりを狙う
    Vector3 bulletDirection = target - bulletPosition;
    bulletDirection.Normalize();

    // 1回に3発出るので、1発のダメージは小さくする
    m_enemyBulletPool->Shoot(
        bulletPosition,
        bulletDirection,
        damage,
        invincibleTime   // 連射は3発とも当たるように、命中後の無敵時間を0にしている
    );

    // 発射SE
    PlaySE(SoundId::ENEMY_SHOOT, SoundVolume::EXISTING);
}

// 範囲攻撃中の腰の高さ（待機との差）。0.25秒ごとの値
float Boss::GetHitOffsetY() const
{
    if (m_attackType != enAttack_Slam)
    {
        return 0.0f;
    }

    static const float table[] = {
        0.0f, 1.0f, -26.0f, -67.0f, 47.0f, 172.0f, 240.0f, 231.0f, 165.0f, 48.0f,
        -95.0f, -80.0f, -56.0f, -57.0f, -67.0f, -55.0f, -15.0f, 8.0f, 3.0f
    };
    const int count = sizeof(table) / sizeof(table[0]);

    float position = m_attackElapsed / 0.25f;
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