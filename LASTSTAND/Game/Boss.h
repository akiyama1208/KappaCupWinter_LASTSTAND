#pragma once
#include "Enemy.h"

class EnemyBulletPool;

class Boss : public Enemy
{
public:
    bool Start() override;
    void Update() override;

    // 弾の当たり判定の高さのずれ（範囲攻撃のジャンプ・しゃがみに合わせる）
    float GetHitOffsetY() const;

    // 範囲攻撃の、予備動作から、着地して立ち上がるまでの少しの間（この間は、弾が当たらない）
    bool IsInAir() const
    {
        return m_attackType == enAttack_Slam &&
            (!m_hasSlamHit || m_attackElapsed < m_slamImpactTime + SLAM_LAND_INVINCIBLE_TIME);
    }

private:
    static constexpr float SLAM_LAND_INVINCIBLE_TIME = 1.0f;   // 着地してから、弾が当たらない時間

    void Move();
    void Attack();

    // エリアの外へ出る向きの速度を止める
    void LimitMoveToArea();

    // ---- アニメーション ----
    void UpdateHpBar();
    void CheckStagger();               // 被弾でよろめく
    void StartStagger(float duration); // よろめきを始める
    void FireShoulderGun(bool isLeft, int damage, float invincibleTime); // 銃口から弾を1発出す

    enum EnBossClip
    {
        enBossClip_Idle,
        enBossClip_Walk,
        enBossClip_Attack,      // 通常射撃（1発）
        enBossClip_Hit,
        enBossClip_Death,
        enBossClip_Barrage,     // 連射（3発）
        enBossClip_Slam,        // 範囲攻撃
        enBossClip_WalkBack,
        enBossClip_WalkLeft,
        enBossClip_WalkRight,
        enBossClip_Num,
    };
    AnimationClip m_bossClips[enBossClip_Num];
    EnBossClip m_bossState = enBossClip_Idle;
    EnBossClip m_prevBossState = enBossClip_Num;   // 最初のフレームで必ず再生する

    EnBossClip SelectWalkClip();

    // 後ろ歩き・横歩きのtkaを置いたら true にする
    bool m_hasDirectionalClips = false;

    Quaternion m_rotation;             // ボスの向き（銃口の位置計算に使う）

    EnemyBulletPool* m_enemyBulletPool = nullptr;

    // ---- 遠距離・範囲攻撃 ----
    enum EnAttackType
    {
        enAttack_None,
        enAttack_Normal,    // 通常射撃
        enAttack_Barrage,   // 連射
        enAttack_Slam,      // 範囲攻撃
    };

    void StartAttack(EnAttackType type);
    void UpdateAttack();
    EnAttackType ChooseAttack(float distance);

    EnAttackType m_attackType = enAttack_None;   // 攻撃中の種類
    float m_attackElapsed = 0.0f;                // 攻撃開始からの経過時間
    int   m_attackCount = 0;                     // 射撃の切り替え用
    int   m_shotIndex = 0;

    float m_shootTimer = 0.0f;
    float m_attackInterval = 2.5f;               // 攻撃と攻撃の間隔
    float m_attackRange = 2500.0f;               // この距離以内で攻撃する

    // 通常射撃（1発）
    float m_normalShotTime = 0.80f;
    float m_normalDuration = 1.73f;
    bool  m_normalSideLeft = true;               // 次に撃つ肩

    // 連射（3発）
    float m_shotTimes[3] = { 0.70f, 1.10f, 1.50f };
    float m_barrageDuration = 2.6f;

    // 範囲攻撃
    float m_slamImpactTime = 2.37f;              // 着地して衝撃が出る時間
    float m_slamDuration = 8.0f;                 // 範囲攻撃の最大の長さ（アニメーションが終わったら、その前に終わる）
    float m_slamRange = 3500.0f;                 // この距離以内なら範囲攻撃を選ぶ（遠いときは、飛んで近づく）
    float m_slamRadius = 500.0f;                 // 着地点から衝撃の届く範囲
    float m_slamTakeoffTime = 0.93f;             // 踏み切る時間
    float m_slamMaxDistance = 2200.0f;           // 1回で飛ぶ最大距離
    float m_slamStopDistance = 150.0f;           // プレイヤーの手前でこの距離だけ余して着地する
    Vector3 m_slamDirection;                     // 飛ぶ向き
    float m_slamSpeed = 0.0f;                    // 空中の水平速度
    bool  m_slamLaunched = false;                // 踏み切りの向きを決めたか
    int   m_slamDamage = 30;
    float m_slamCooldown = 8.0f;
    float m_slamCooldownTimer = 0.0f;
    bool  m_hasSlamHit = false;

    Vector3 m_muzzleLeft = Vector3(67.8f, 256.9f, 20.2f);
    Vector3 m_muzzleRight = Vector3(-67.0f, 257.8f, 20.0f);

    // よろめき（被弾）
    int   m_lastHp = 0;
    bool  m_isStaggering = false;
    float m_staggerTimer = 0.0f;
    float m_staggerDuration = 1.9f;
    float m_hitCooldown = 0.0f;
    int   m_staggerPercent[3] = { 75, 50, 25 };

    // 死亡
    float m_deathDuration = 8.6f;

    // 近距離攻撃
    float m_meleeTimer = 0.0f;
    float m_meleeInterval = 1.5f;

    // HPが半分以下になったときの強化
    bool  m_isEnraged = false;
    float m_damageRate = 1.0f;
    float m_intervalRate = 1.0f;

    // 後退
    float m_retreatDistance = 800.0f;
    float m_retreatSpeed = 250.0f;
    float m_approachMargin = 200.0f;

    // ボスが動けるエリア
    Vector3 m_areaMin = Vector3(14000.0f, 0.0f, -2000.0f);
    Vector3 m_areaMax = Vector3(16000.0f, 0.0f, 2000.0f);
};