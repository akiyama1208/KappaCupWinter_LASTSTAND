#include "stdafx.h"
#include "Enemy.h"
#include "Player.h"
#include "sound/SoundSource.h"

bool Enemy::Start()
{
    m_position = Vector3(3000.0f, 0.0f, 50.0f);
    m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);

    // プレイヤーを取得
    m_player = FindGO<Player>("player");

    //アニメーションクリップをロードする
    m_animationClips[enAnimationClip_Idle].Load("Assets/animData/enemy1_idle.tka");
    m_animationClips[enAnimationClip_Idle].SetLoopFlag(true);
    m_animationClips[enAnimationClip_Walk].Load("Assets/animData/enemy1_walk.tka");
    m_animationClips[enAnimationClip_Walk].SetLoopFlag(true);
    m_animationClips[enAnimationClip_Attack].Load("Assets/animData/enemy1_attack.tka");
    m_animationClips[enAnimationClip_Attack].SetLoopFlag(false);
    m_animationClips[enAnimationClip_Death].Load("Assets/animData/enemy1_death.tka");
    m_animationClips[enAnimationClip_Death].SetLoopFlag(false);

    // 敵モデルを読み込む
    m_modelRender.Init("Assets/modelData/robot_start_TKM/robot_start.tkm", m_animationClips, enAnimationClip_Num, enModelUpAxisY);
    m_modelRender.SetPosition(Vector3(m_position.x, m_position.y + 75.0f, m_position.z));
    m_modelRender.Update();

    // 当たり判定を初期化
    m_characterController.Init(40.0f, 70.0f, m_position);

    m_hpFontRender.SetPosition(m_hpFontPosition);

    // HPバーの背景
    m_hpBarBackRender.Init("Assets/sprite/white.dds", 200.0f, 15.0f);
    m_hpBarBackRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarBackRender.SetPosition(Vector3(-50.0f, 480.0f, 0.0f));
    m_hpBarBackRender.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 1.0f));

    // HPバー本体
    m_hpBarRender.Init("Assets/sprite/white.dds", 200.0f, 15.0f);
    m_hpBarRender.SetPivot(Vector2(0.0f, 0.5f));
    m_hpBarRender.SetPosition(Vector3(-50.0f, 480.0f, 0.0f));
    m_hpBarRender.SetMulColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));

    return true;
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
        m_deathTimer += 1.0f / 60.0f;
        PlayAnimation();
        m_modelRender.Update();
        if (m_deathTimer >= 4.6f)   // 死亡アニメーションの長さ
        {
            DeleteGO(this);
        }
        return;
    }

    // プレイヤーがいなければ処理を終了
    if (m_player == nullptr)
    {
        return;
    }

    // プレイヤーがゲームオーバーなら敵を停止
    if (m_player->IsGameOver())
    {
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

        m_modelRender.SetRotation(rotation);
    }

    float detectionRange = 1500.0f;   // 追跡を始める距離
    float attackRange = 175.0f;    // 攻撃する距離
    float attackTime = 2.6f;      // 攻撃アニメーションの長さ（秒）
    float attackWait = 0.5f;      // 攻撃と攻撃の間の待ち時間（秒）

    if (distance <= attackRange)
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
            m_player->TakeDamage(25);
        }
    }
    else if (distance <= detectionRange)
    {
        // 追跡
        m_attackTimer = 0.0f;
        m_hasHit = false;
        direction.Normalize();
        m_moveSpeed = direction * m_moveSpeedValue;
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

    m_position = m_characterController.Execute(m_moveSpeed, 1.0f / 60.0f);

    Vector3 modelPosition = m_position;
    modelPosition.y += 75.0f;

    m_modelRender.SetPosition(modelPosition);
    PlayAnimation();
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
    }

    m_previousAnimationState = m_animationState;
}

void Enemy::Render(RenderContext& rc)
{
    m_modelRender.Draw(rc);

    // 敵の名前だけ表示
    m_hpFontRender.SetPosition(m_hpFontPosition);
    m_hpFontRender.SetText(m_hpLabel);
    m_hpFontRender.Draw(rc);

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
        SoundSource* se = NewGO<SoundSource>(0);
        se->Init(6);
        se->SetVolume(3.5f);
        se->Play(false);

        // 死亡アニメーションを始める
        m_isDead = true;
        m_moveSpeed = Vector3(0.0f, 0.0f, 0.0f);
        m_animationState = enAnimationState_Death;
        return;
    }

    // HPをログに表示
    char text[100];
    sprintf_s(text, "Enemy HP: %d\n", m_hp);
    OutputDebugStringA(text);
}