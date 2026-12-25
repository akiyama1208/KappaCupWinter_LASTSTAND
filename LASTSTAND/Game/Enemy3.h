#pragma once
#include "Enemy.h"

class Enemy3 : public Enemy
{
public:
    bool Start() override;
    void Update() override;

    // 弾の当たり判定用の中心（ジャンプ中は高さが上がる）
    Vector3 GetHitCenter() const;

    // ジャンプ攻撃の、予備動作から、着地して立ち上がるまでの少しの間（この間は、弾が当たらない）
    bool IsInAir() const
    {
        return m_jumpPhase == enJumpPhase_Windup ||
            m_jumpPhase == enJumpPhase_Air ||
            (m_jumpPhase == enJumpPhase_Recover && m_jumpTimer < LAND_TIME + LAND_INVINCIBLE_TIME);
    }

private:
    static constexpr float LAND_TIME = 2.37f;               // 着地の時間（アニメーションの秒）
    static constexpr float LAND_INVINCIBLE_TIME = 1.0f;     // 着地してから、弾が当たらない時間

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
    void ShowLandingRange();
    float GetJumpHeight() const;

    // 後ろ歩きのクリップを足すため、この敵専用のクリップ一覧を持つ（0〜4は共通、5が後ろ歩き）
    static constexpr int WALK_BACK_CLIP = enAnimationClip_Num;
    AnimationClip m_enemy3Clips[enAnimationClip_Num + 1];
    bool m_isPlayerCovered = false;       // プレイヤーが車やドラム缶のそばにいるか
    bool m_isWalkBack = false;            // 後ろへ下がっているか
    bool m_isWalkBackPlaying = false;     // 後ろ歩きを再生中か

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