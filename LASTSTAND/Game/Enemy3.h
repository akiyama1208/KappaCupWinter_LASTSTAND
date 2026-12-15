#pragma once
#include "Enemy.h"

class Enemy3 : public Enemy
{
public:
    bool Start() override;
    void Update() override;

    // 弾の当たり判定用の中心（ジャンプ中は高さが上がる）
    Vector3 GetHitCenter() const;

    // 空中にいるか（ジャンプで飛んでいる間は、弾が当たらない）
    bool IsInAir() const
    {
        return m_jumpPhase == enJumpPhase_Air;
    }

private:
    // ジャンプ攻撃の段階
    enum EnJumpPhase
    {
        enJumpPhase_None,      // ジャンプしていない
        enJumpPhase_Windup,    // しゃがんで溜める
        enJumpPhase_Air,       // 空中（プレイヤーへ飛ぶ）
        enJumpPhase_Recover,   // 着地後の硬直
    };

    void StartJump();
    void UpdateJump();
    float GetJumpHeight() const;

    EnJumpPhase m_jumpPhase = enJumpPhase_None;
    float m_jumpTimer = 0.0f;
    float m_jumpCooldown = 2.0f;          // 次のジャンプまでの時間
    bool  m_hasLandDamage = false;        // 着地ダメージを与えたか

    Vector3 m_jumpDirection;              // 飛ぶ向き
    float   m_jumpSpeed = 0.0f;           // 空中の水平速度

    // ジャンプ攻撃の設定
    float m_jumpStartRange = 1100.0f;     // この距離以内ならジャンプする
    float m_jumpMinRange = 300.0f;        // これより近いときはジャンプしない
    float m_jumpMaxDistance = 900.0f;     // 1回で飛ぶ最大距離
    float m_jumpInterval = 2.0f;          // ジャンプ後の待ち時間
    float m_landRadius = 300.0f;          // 着地ダメージの範囲
    int   m_landDamage = 35;
    float m_stopDistance = 350.0f;        // 追跡で止まる距離
};