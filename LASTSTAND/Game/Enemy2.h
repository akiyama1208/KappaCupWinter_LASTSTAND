#pragma once
#include "sound/SoundSource.h"
#include "ObstacleAvoid.h"

class Player;
class EnemyBulletPool;

class Enemy2 : public IGameObject
{
public:
    bool Start();
    void Update();
    void Render(RenderContext& rc);

    void TakeDamage(int damage);

    bool IsDead() const { return m_isDead; }

    // 出現位置を指定する（Startの前に呼ぶ。呼ばなければ元の位置）
    void SetSpawnPosition(const Vector3& position)
    {
        m_spawnPosition = position;
        m_hasSpawnPosition = true;
    }

    Vector3 GetPosition() const { return m_position; }

    // 弾の当たり判定用（モデルの大きさに連動）
    Vector3 GetHitCenter() const { return Vector3(m_position.x, m_position.y + m_modelOffsetY + 480.0f * m_modelScale, m_position.z); }
    float   GetHitRadius() const { return 320.0f * m_modelScale; }

private:
    enum EnemyAnimationClip
    {
        enAnimationClip_Idle,
        enAnimationClip_Walk,
        enAnimationClip_Attack,
        enAnimationClip_Death,
        enAnimationClip_Hit,
        enAnimationClip_WalkBack,
        enAnimationClip_Num
    };

    enum EnemyAnimationState
    {
        enAnimationState_Idle,
        enAnimationState_Walk,
        enAnimationState_Attack,
        enAnimationState_Death,
        enAnimationState_Hit,
        enAnimationState_WalkBack
    };

    void PlayAnimation();
    void UpdateAimPitch(float distance, float deltaTime);
    void ApplyModelTransform();
    Vector3 GetMuzzlePosition() const;
    void Shoot();

private:
    ModelRender          m_modelRender;
    CharacterController  m_characterController;
    AnimationClip        m_animationClips[enAnimationClip_Num];
    int                  m_animationState = enAnimationState_Idle;
    int                  m_previousAnimationState = -1;

    Player* m_player = nullptr;
    EnemyBulletPool* m_enemyBulletPool = nullptr;

    Vector3              m_position = Vector3::Zero;
    Vector3              m_spawnPosition = Vector3::Zero;
    ObstacleAvoider      m_avoider;   // 障害物があったら横へよける
    bool                 m_hasSpawnPosition = false;
    Vector3              m_moveSpeed = Vector3::Zero;
    Quaternion           m_rotation = Quaternion::Identity;        // 向き（左右だけ）
    Quaternion           m_modelRotation = Quaternion::Identity;   // モデルの向き（左右＋銃口の上下）
    Vector3              m_modelPosition = Vector3::Zero;          // モデルの位置（傾きで体がずれないように補正した値）
    float                m_aimPitch = 0.0f;                        // 銃口を下へ向ける角度（ラジアン）
    float                m_moveSpeedValue = 120.0f;

    float                m_modelScale = 0.5f;       // モデルの大きさ（高さ約950 → 約475）。当たり判定もこの値に連動する
    float                m_modelOffsetY = 0.0f;

    float                m_detectionRange = 3500.0f;   // これより遠いと追ってこない
    float                m_attackRange = 2300.0f;      // この距離以内なら止まって撃つ
    float                m_retreatDistance = 1000.0f;  // これより近づかれたら離れる
    float                m_retreatSpeed = 280.0f;
    float                m_attackInterval = 1.8f;
    float                m_attackTimer = 0.0f;
    float                m_shootDelay = 0.8f;       // 攻撃アニメ開始から発射までの時間（反動のピーク）
    float                m_attackElapsed = 0.0f;
    bool                 m_hasShot = false;

    bool                 m_isHit = false;           // 被弾アニメーション中か
    float                m_hitTimer = 0.0f;
    float                m_hitTime = 1.43f;         // 被弾アニメーションの長さ（秒）

    bool                 m_isDead = false;          // 死亡アニメーション中か
    float                m_deathTimer = 0.0f;
    float                m_deathTime = 8.5f;        // 死亡アニメーションの長さ（秒）

    int                  m_hp = 100;
    int                  m_maxHp = 100;
    SpriteRender         m_hpLabelRender;           // HPの文字（画像）
    SpriteRender         m_hpBarBackRender;
    SpriteRender         m_hpBarRender;
};