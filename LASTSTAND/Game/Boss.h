#pragma once
#include "Enemy.h"

class EnemyBulletPool;

class Boss : public Enemy
{
public:
    bool Start() override;
    void Update() override;

private:
    void Move();
    void Attack();

    // エリアの外へ出る向きの速度を止める
    void LimitMoveToArea();

    // ---- アニメーション ----
    void UpdateHpBar();
    void CheckStagger();               // 被弾でよろめく
    void StartStagger(float duration); // よろめきを始める
    void StartShooting();              // 肩の銃口からの連射を始める
    void UpdateShooting();             // 連射の進行（弾を出すタイミング）
    void FireShoulderGun(bool isLeft); // 銃口から弾を1発出す

    enum EnBossClip
    {
        enBossClip_Idle,
        enBossClip_Walk,
        enBossClip_Attack,
        enBossClip_Hit,
        enBossClip_Death,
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

    // 遠距離攻撃（肩の銃口から3発）
    float m_shootTimer = 0.0f;
    float m_attackInterval = 2.5f;
    float m_attackRange = 2500.0f;
    bool  m_isShooting = false;
    float m_shootElapsed = 0.0f;
    int   m_shotIndex = 0;
    float m_shotTimes[3] = { 0.70f, 1.10f, 1.50f };
    float m_shootDuration = 2.6f;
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

    // 突進攻撃
    float m_chargeTimer = 0.0f;
    float m_chargeInterval = 5.0f;
    float m_chargeDuration = 1.0f;
    float m_chargeElapsed = 0.0f;

    bool m_isCharging = false;
    bool m_hasHitPlayer = false;
    Vector3 m_chargeDirection;

    // 近距離攻撃
    float m_meleeTimer = 0.0f;
    float m_meleeInterval = 1.5f;

    // 後退
    float m_retreatDistance = 800.0f;
    float m_retreatSpeed = 250.0f;
    float m_approachMargin = 200.0f;

    // ボスが動けるエリア
    Vector3 m_areaMin = Vector3(14000.0f, 0.0f, -1000.0f);
    Vector3 m_areaMax = Vector3(16000.0f, 0.0f, 1000.0f);
};