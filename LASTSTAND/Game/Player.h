#pragma once

class Bullet;
class Aim;
class GameCamera;

class Player : public IGameObject
{
public:
	Player();
	~Player();
	//更新処理
	void Update();
	//描画処理
	void Render(RenderContext& rc);
	//移動処理
	void Move();
	//回転処理
	void Rotation();
	//ステート処理
	void ManageState();
	// 射撃処理
	void Shoot();
	// ダメージ処理（invincibleTime：被弾後の無敵時間。通常は1秒 / isHeavy：倒れるほどの大ダメージか）
	void TakeDamage(int damage, float invincibleTime = 1.0f, bool isHeavy = false);
	// 現在のHPを取得
	int GetHP() const
	{
		return m_hp;
	}
	// ゲームオーバー状態を取得
	bool IsGameOver() const
	{
		return m_isGameOver;
	}
	// 死亡アニメーションが終わったか（ゲームオーバー画面を出すタイミング）
	bool IsDeathFinished() const
	{
		return m_isGameOver && m_deathTimer >= DEATH_ANIM_TIME;
	}
	// ゲームクリア時に操作と射撃を止める
	void SetGameClear()
	{
		m_isGameClear = true;
	}
	// HPを回復
	void Heal(int amount);
	// 弾数を回復
	void RecoverAmmo(int amount);
	bool Start() override;
	// しゃがみ状態を取得
	bool IsCrouching() const
	{
		return m_isCrouching;
	}
	// エイム状態を取得
	bool IsAiming() const
	{
		return m_isAiming;
	}
	// リロード処理
	void Reload();
	// リロード状態の更新
	void UpdateReload();
	// アニメーションを選んで再生する
	void PlayAnimationByState();
	void UpdateFootstep(int clip);	// 足が地面に着く瞬間に足音を鳴らす
	int GetMoveClip() const;	// 移動の向きに合った歩き・走りのアニメーションを選ぶ
	void SetLimitMinX(float x) { m_limitMinX = x; }


	//メンバ変数
	ModelRender m_modelRender;
	// アニメーション
	enum EnPlayerClip
	{
		enPlayerClip_Idle,		// 待機
		enPlayerClip_AimIdle,	// エイム待機
		enPlayerClip_Walk,		// 歩き
		enPlayerClip_Run,		// 走り
		enPlayerClip_RunFire,	// 走りながら射撃
		enPlayerClip_FireHip,	// 腰撃ち
		enPlayerClip_FireAim,	// エイム射撃
		enPlayerClip_Reload,	// リロード
		enPlayerClip_Hit,		// 被弾
		enPlayerClip_CrouchIdle,	// しゃがみ待機
		enPlayerClip_CrouchWalk,	// しゃがみ歩き
		enPlayerClip_HitHeavy,	// 大ダメージ（ジャンプ攻撃など）で倒れる
		enPlayerClip_Death,		// 死亡
		enPlayerClip_WalkBack,	// 後ろ歩き（エイム中）
		enPlayerClip_WalkLeft,	// 左歩き（エイム中）
		enPlayerClip_WalkRight,	// 右歩き（エイム中）
		enPlayerClip_RunBack,	// 後ろ走り（エイム中）
		enPlayerClip_RunLeft,	// 左走り（エイム中）
		enPlayerClip_RunRight,	// 右走り（エイム中）
		enPlayerClip_Num,
	};
	AnimationClip m_animationClips[enPlayerClip_Num];
	FontRender m_ammoFontRender;
	FontRender m_reloadFontRender;
	// HPバー表示
	SpriteRender m_hpBarBackRender;
	SpriteRender m_hpBarRender;
	Vector3 position;
	CharacterController characterController;
	Vector3 moveSpeed;
	Quaternion rotation;
	Vector3 m_facing = Vector3(1.0f, 0.0f, 0.0f);	// プレイヤーが向いている水平方向
	int playerState = 0;
	float m_shootCooldown = 0.0f;
	// リロード管理
	int m_footClip = -1;              // 足音を数えているアニメーション
	float m_footTimer = 0.0f;         // そのアニメーションの経過時間
	bool m_isReloading = false;       // リロード中か
	float m_reloadTimer = 0.0f;       // リロード経過時間
	float m_reloadTime = 3.3f;        // リロードにかかる時間（アニメーションの長さに合わせる）
	bool m_reloadOutSEPlayed = false; // マガジンを抜く音を鳴らしたか
	bool m_reloadInSEPlayed = false;  // マガジンを入れる音を鳴らしたか
	int m_ammo = 30;                 // 現在の弾数
	int m_maxAmmo = 30;              // 最大弾数
	int m_ammoRecovery = 10;         // 回復する弾数
	int m_hp = 100;                  // プレイヤーのHP
	int m_maxHp = 100;
	bool m_isGameOver = false;       // ゲームオーバー状態
	bool m_isGameClear = false;      // ゲームクリア状態
	float m_invincibleTimer = 0.0f;  // ダメージを受けた後の無敵時間
	static const int BULLET_POOL_SIZE = 30; // プレイヤー弾のプール
	Bullet* m_bulletPool[BULLET_POOL_SIZE] = {};
	bool m_isAiming = false;  // エイム状態
	bool m_isCrouching = false; // しゃがみ状態
	Aim* m_aim = nullptr;    // 照準
	GameCamera* m_gameCamera = nullptr;
	float m_limitMinX = -1.0e9f;
	bool m_isDash = false;           // ダッシュ中か
	float m_fireAnimTimer = 0.0f;    // 射撃アニメーションを続ける残り時間
	float m_hitAnimTimer = 0.0f;     // 被弾アニメーションの残り時間
	float m_deathTimer = 0.0f;       // 死亡してからの経過時間
	static constexpr float DEATH_ANIM_TIME = 3.8f;	// 死亡アニメーションの長さ
	float m_heavyHitTimer = 0.0f;    // 大ダメージで倒れている残り時間（操作不能）
};
