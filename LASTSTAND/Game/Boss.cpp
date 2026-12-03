#include "stdafx.h"
#include "Boss.h"
#include "Player.h"
#include "EnemyBulletPool.h"
#include "sound/SoundSource.h"

bool Boss::Start()
{
    // HP
    m_hp = 500;
    m_maxHp = 500;

    // HP表示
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
    m_position = Vector3(15000.0f, 0.0f, 50.0f);
    m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

    // 通常移動速度
    m_moveSpeedValue = 100.0f;

    // プレイヤー取得
    m_player = FindGO<Player>("player");

    // 敵弾プール取得
    m_enemyBulletPool =
        FindGO<EnemyBulletPool>("enemyBulletPool");

    // モデル
    m_modelRender.Init("Assets/modelData/boss/BossMech.tkm");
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

    // 移動
    Move();

    m_position = m_characterController.Execute(
        m_moveSpeed,
        1.0f / 60.0f
    );

    // 突進中の接触判定
    if (m_isCharging && !m_hasHitPlayer)
    {
        Vector3 distance = m_player->position - m_position;
        distance.y = 0.0f;

        if (distance.Length() < 350.0f)
        {
            m_player->TakeDamage(25);
            m_hasHitPlayer = true;
        }
    }

    // 攻撃
    Attack();

    // モデル更新
    m_modelRender.SetPosition(m_position);
    m_modelRender.Update();

    // HPバー更新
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

        m_modelRender.SetRotation(rotation);
    }

    // 突進中
    if (m_isCharging)
    {
        m_chargeElapsed += deltaTime;

        m_moveSpeed = m_chargeDirection * 700.0f;

        if (m_chargeElapsed >= m_chargeDuration)
        {
            m_isCharging = false;
            m_chargeElapsed = 0.0f;
            m_chargeTimer = 0.0f;
        }

        return;
    }

    // 突進タイマー
    m_chargeTimer += deltaTime;

    // 一定時間経過したら突進
    if (m_chargeTimer >= m_chargeInterval &&
        distance > 300.0f &&
        distance < 1800.0f)
    {
        direction.Normalize();

        m_chargeDirection = direction;
        m_isCharging = true;
        m_chargeElapsed = 0.0f;
        m_hasHitPlayer = false;

        m_moveSpeed = m_chargeDirection * 700.0f;

        return;
    }

    // 通常追跡
    if (distance > 300.0f)
    {
        direction.Normalize();
        m_moveSpeed = direction * m_moveSpeedValue;
    }
    else
    {
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
    }
}

void Boss::Attack()
{
    const float deltaTime = 1.0f / 60.0f;

    Vector3 direction = m_player->position - m_position;
    direction.y = 0.0f;

    float distance = direction.Length();

    // 近距離攻撃
    if (distance < 300.0f)
    {
        m_meleeTimer += deltaTime;

        if (m_meleeTimer >= m_meleeInterval)
        {
            m_player->TakeDamage(35);
            m_meleeTimer = 0.0f;
        }
    }
    else
    {
        m_meleeTimer = 0.0f;
    }

    // 突進中は遠距離攻撃しない
    if (m_isCharging)
    {
        return;
    }

    // 遠距離攻撃
    m_attackTimer += deltaTime;

    if (m_attackTimer >= m_attackInterval)
    {
        m_attackTimer = 0.0f;

        if (m_enemyBulletPool != nullptr)
        {
            Vector3 bulletPosition = m_position;
            bulletPosition.y += 100.0f;

            Vector3 bulletDirection =
                m_player->position - bulletPosition;

            bulletDirection.Normalize();

            m_enemyBulletPool->Shoot(
                bulletPosition,
                bulletDirection
            );

            // 発射SE
            SoundSource* se = NewGO<SoundSource>(0);
            se->Init(4);
            se->SetVolume(3.5f);
            se->Play(false);
        }
    }
}