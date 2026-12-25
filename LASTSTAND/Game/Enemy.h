#pragma once
#include "ObstacleAvoid.h"

class Player;

class Enemy : public IGameObject
{
public:
    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;
    void PlayAnimation();

    const Vector3& GetPosition() const
    {
        return m_position;
    }

    void TakeDamage(int damage);

    // 死亡中かどうか（死亡アニメーション中も true）
    bool IsDead() const
    {
        return m_isDead;
    }

    // 現在のHPを取得
    int GetHP() const
    {
        return m_hp;
    }

    // 最大HPを取得
    int GetMaxHP() const
    {
        return m_maxHp;
    }

    // 出現位置を指定する（Startの前に呼ぶ。呼ばなければ元の位置）
    void SetSpawnPosition(const Vector3& position)
    {
        m_spawnPosition = position;
        m_hasSpawnPosition = true;
    }

    nsK2EngineLow::RigidBody* GetRigidBody()
    {
        return m_characterController.GetRigidBody();
    }

protected:
    // HPの文字とバーを用意する（Startで呼ぶ）
    void InitHpUi(const char* labelPath, float labelWidth, const Vector4& barColor);

    ModelRender m_modelRender;
    CharacterController m_characterController;

    // アニメーションクリップ
    enum EnAnimationClip
    {
        enAnimationClip_Idle,
        enAnimationClip_Walk,
        enAnimationClip_Attack,
        enAnimationClip_Death,
        enAnimationClip_Hit,
        enAnimationClip_Num,
    };

    AnimationClip m_animationClips[enAnimationClip_Num];
    // 1体目は、後ろ歩きのクリップを足した一覧を使う（0〜4は共通、5が後ろ歩き）
    static constexpr int ENEMY1_WALK_BACK_CLIP = enAnimationClip_Num;
    AnimationClip m_enemy1Clips[enAnimationClip_Num + 1];
    bool m_isWalkBack = false;            // 後ろへ下がっているか
    bool m_isWalkBackPlaying = false;     // 後ろ歩きを再生中か

    // アニメーションの状態
    enum EnAnimationState
    {
        enAnimationState_Idle,
        enAnimationState_Walk,
        enAnimationState_Attack,
        enAnimationState_Death,
        enAnimationState_Hit,
    };

    EnAnimationState m_animationState = enAnimationState_Idle;
    EnAnimationState m_previousAnimationState = enAnimationState_Death;

    // 敵のHPの文字（画像）
    SpriteRender m_hpLabelRender;

    // 敵のHPバー
    SpriteRender m_hpBarBackRender;
    SpriteRender m_hpBarRender;

    Vector3 m_position;
    Vector3 m_moveSpeed;
    Quaternion m_rotation = Quaternion::Identity;   // 向いている向き（死亡エフェクトの位置に使う）

    Vector3 m_spawnPosition;
    ObstacleAvoider m_avoider;   // 障害物があったら横へよける
    bool m_isPlayerInCover = false;   // プレイヤーが車やドラム缶のそばにいるか
    bool    m_hasSpawnPosition = false;

    Player* m_player = nullptr;

    int   m_footState = -1;       // 足音を数えているアニメーション
    float m_footTimer = 0.0f;     // その経過時間

    float m_moveSpeedValue = 123.0f;   // 歩きのアニメーションに合わせた速さ

    // HP
    int m_hp = 100;
    int m_maxHp = 100;

    bool  m_isDead = false;       // 死亡中か
    float m_deathTimer = 0.0f;    // 死亡アニメーションの経過時間
    float m_attackTimer = 0.0f;   // 攻撃の経過時間
    bool  m_hasHit = false;       // 今回の攻撃でダメージを与えたか

    bool  m_isHit = false;        // 被弾アニメーション中か
    float m_hitTimer = 0.0f;      // 被弾アニメーションの経過時間
};