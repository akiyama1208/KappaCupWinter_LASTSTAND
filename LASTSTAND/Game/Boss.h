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

    EnemyBulletPool* m_enemyBulletPool = nullptr;

    // 遠距離攻撃
    float m_attackTimer = 0.0f;
    float m_attackInterval = 2.5f;
    float m_attackRange = 2500.0f;      // これより遠いと撃たない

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

    // 後退（追加）
    float m_retreatDistance = 800.0f;   // これより近いと下がる
    float m_retreatSpeed = 250.0f;      // 下がる速さ
    float m_approachMargin = 200.0f;    // 接近は後退距離+この値で止める

    // ボスが動けるエリア（追加）
    // ★仮の値。Start() で実際のボス用エリアに合わせてください
    Vector3 m_areaMin = Vector3(14000.0f, 0.0f, -1000.0f);
    Vector3 m_areaMax = Vector3(16000.0f, 0.0f, 1000.0f);
};
