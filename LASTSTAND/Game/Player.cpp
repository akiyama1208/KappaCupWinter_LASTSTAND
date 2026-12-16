#include "stdafx.h"
#include "HudLayout.h"
#include "Player.h"
#include "Bullet.h"
#include "Enemy.h"
#include "Enemy2.h"
#include "Boss.h"
#include "Aim.h"
#include "SoundId.h"
#include "EffectId.h"
#include "SceneSound.h"
#include "GameCamera.h"
#include "PlayerArea.h"
#include "AmmoHud.h"
#include "physics/Physics.h"
#include <stdio.h>
#include <vector>
#include <Windows.h>

namespace
{
	const float HEAL_EFFECT_HEIGHT = 80.0f;	// 回復エフェクトを出す高さ
	const float HEAL_EFFECT_FOLLOW_TIME = 3.0f;	// 回復エフェクトがプレイヤーについてくる最大の時間（秒）。途中で消えたら、そこで終わる
	bool g_isHealEffectFollowing = false;

	// 銃口の光：移動しながら撃っても、プレイヤーについてくるようにする
	const float MUZZLE_FLASH_FOLLOW_TIME = 0.25f;	// ついてくる時間（秒）
	struct MuzzleFlash
	{
		EffectEmitter* emitter;
		Vector3 offset;		// プレイヤーからの位置
		float timer;
	};
	std::vector<MuzzleFlash> g_muzzleFlashes;
	float g_healEffectTimer = 0.0f;
	const char* HEAL_EFFECT_NAME = "healEffect";
	const float MUZZLE_HEIGHT = 110.0f;		// 弾の発射位置の高さ
	const float MUZZLE_HEIGHT_CROUCH = 75.0f;	// しゃがみ中の弾の発射位置の高さ
	const float CROUCH_MOVE_SPEED = 200.0f;	// しゃがみ中の移動速度（走れない）
	const float MUZZLE_FORWARD = 90.0f;		// 弾の発射位置の前方距離
	const float HIT_ANIM_TIME = 0.6f;		// 被弾アニメーションの長さ
	const float HEAVY_HIT_TIME = 4.2f;		// 倒れて起き上がるまでの時間（アニメーションの長さ）
	const float RELOAD_SE_OUT_TIME = 0.75f;	// マガジンを抜く音を鳴らす時間（リロード開始から）
	const float RELOAD_SE_IN_TIME = 1.95f;	// マガジンを入れる音を鳴らす時間

	// 足が地面に着く時間（アニメーションの長さ、1回目、2回目）
	struct FootstepTiming
	{
		int clip;
		float duration;
		float first;
		float second;
		float volume;
	};
}

Player::Player()
{
	//モデルを読み込む
	// アニメーションクリップをロードする
	m_animationClips[enPlayerClip_Idle].Load("Assets/animData/player_idle.tka");
	m_animationClips[enPlayerClip_Idle].SetLoopFlag(true);
	m_animationClips[enPlayerClip_AimIdle].Load("Assets/animData/player_aim_idle.tka");
	m_animationClips[enPlayerClip_AimIdle].SetLoopFlag(true);
	m_animationClips[enPlayerClip_Walk].Load("Assets/animData/player_walk.tka");
	m_animationClips[enPlayerClip_Walk].SetLoopFlag(true);
	m_animationClips[enPlayerClip_Run].Load("Assets/animData/player_run.tka");
	m_animationClips[enPlayerClip_Run].SetLoopFlag(true);
	m_animationClips[enPlayerClip_RunFire].Load("Assets/animData/player_run_fire.tka");
	m_animationClips[enPlayerClip_RunFire].SetLoopFlag(true);
	m_animationClips[enPlayerClip_FireHip].Load("Assets/animData/player_fire_hip.tka");
	m_animationClips[enPlayerClip_FireHip].SetLoopFlag(true);
	m_animationClips[enPlayerClip_FireAim].Load("Assets/animData/player_fire_aim.tka");
	m_animationClips[enPlayerClip_FireAim].SetLoopFlag(true);
	m_animationClips[enPlayerClip_Reload].Load("Assets/animData/player_reload.tka");
	m_animationClips[enPlayerClip_Reload].SetLoopFlag(false);
	m_animationClips[enPlayerClip_Hit].Load("Assets/animData/player_hit.tka");
	m_animationClips[enPlayerClip_Hit].SetLoopFlag(false);
	m_animationClips[enPlayerClip_CrouchIdle].Load("Assets/animData/player_crouch_idle.tka");
	m_animationClips[enPlayerClip_CrouchIdle].SetLoopFlag(true);
	m_animationClips[enPlayerClip_CrouchWalk].Load("Assets/animData/player_crouch_walk.tka");
	m_animationClips[enPlayerClip_CrouchWalk].SetLoopFlag(true);
	m_animationClips[enPlayerClip_HitHeavy].Load("Assets/animData/player_hit_heavy.tka");
	m_animationClips[enPlayerClip_HitHeavy].SetLoopFlag(false);
	m_animationClips[enPlayerClip_Death].Load("Assets/animData/player_death.tka");
	m_animationClips[enPlayerClip_Death].SetLoopFlag(false);
	m_animationClips[enPlayerClip_WalkBack].Load("Assets/animData/player_walk_back.tka");
	m_animationClips[enPlayerClip_WalkBack].SetLoopFlag(true);
	m_animationClips[enPlayerClip_WalkLeft].Load("Assets/animData/player_walk_left.tka");
	m_animationClips[enPlayerClip_WalkLeft].SetLoopFlag(true);
	m_animationClips[enPlayerClip_WalkRight].Load("Assets/animData/player_walk_right.tka");
	m_animationClips[enPlayerClip_WalkRight].SetLoopFlag(true);
	m_animationClips[enPlayerClip_RunBack].Load("Assets/animData/player_run_back.tka");
	m_animationClips[enPlayerClip_RunBack].SetLoopFlag(true);
	m_animationClips[enPlayerClip_RunLeft].Load("Assets/animData/player_run_left.tka");
	m_animationClips[enPlayerClip_RunLeft].SetLoopFlag(true);
	m_animationClips[enPlayerClip_RunRight].Load("Assets/animData/player_run_right.tka");
	m_animationClips[enPlayerClip_RunRight].SetLoopFlag(true);

	// 銃つきのスキンモデル（このモデルはY軸が上）
	m_modelRender.Init("Assets/modelData/navy_player/navy_soldier_gun.tkm",
		m_animationClips, enPlayerClip_Num, enModelUpAxisY);
	// 初期位置
	position = Vector3(150.0f, 0.0f, 0.0f);
	// 最初は進行方向（+X）を向く
	rotation.SetRotationYFromDirectionXZ(Vector3(1.0f, 0.0f, 0.0f));
	m_modelRender.SetRotation(rotation);
	//キャラコンを初期化する
	characterController.Init(40.0f, 75.0f, position);
	// 弾数表示の位置
	m_ammoFontRender.SetPosition(Vector3(400.0f, -300.0f, 0.0f));
	// リロード表示の位置
	m_reloadFontRender.SetPosition(Vector3(400.0f, -250.0f, 0.0f));
	m_reloadFontRender.SetText(L"");
	// HPバーの背景
	m_hpBarBackRender.Init("Assets/sprite/white.dds", HudLayout::PLAYER_BAR_WIDTH, HudLayout::PLAYER_BAR_HEIGHT);
	m_hpBarBackRender.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBarBackRender.SetPosition(Vector3(HudLayout::PLAYER_BAR_X, HudLayout::PLAYER_BAR_Y, 0.0f));
	// 背景を灰色にする
	m_hpBarBackRender.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 1.0f));
	// HPバー本体
	m_hpBarRender.Init("Assets/sprite/white.dds", HudLayout::PLAYER_BAR_WIDTH, HudLayout::PLAYER_BAR_HEIGHT);
	m_hpBarRender.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBarRender.SetPosition(Vector3(HudLayout::PLAYER_BAR_X, HudLayout::PLAYER_BAR_Y, 0.0f));
	// HPバーを緑色にする
	m_hpBarRender.SetMulColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));
}

bool Player::Start()
{
	// 前回のエフェクトの情報を消しておく（リトライ時に消えたエフェクトを触らないため）
	g_muzzleFlashes.clear();
	g_isHealEffectFollowing = false;

	// 照準を取得
	m_aim = FindGO<Aim>("aim");

	// カメラを取得
	m_gameCamera = FindGO<GameCamera>("gameCamera");

	// プレイヤー弾を30発生成
	for (int i = 0; i < BULLET_POOL_SIZE; i++)
	{
		m_bulletPool[i] = NewGO<Bullet>(0, "bullet");
		m_bulletPool[i]->InitPool();
	}

	return true;
}

Player::~Player()
{

}

void Player::Update()
{
	// ゲームオーバーならプレイヤーの処理を停止
	if (m_isGameOver)
	{
		// 死亡アニメーションだけ再生する
		m_deathTimer += 1.0f / 60.0f;

		// 体が地面に着く瞬間の音
		if (PassedTime(m_deathTimer, 1.0f / 60.0f, 1.1f))
		{
			PlaySE(SoundId::BODY_KNEE, SoundVolume::BODY_KNEE);
		}
		if (PassedTime(m_deathTimer, 1.0f / 60.0f, 1.7f))
		{
			PlaySE(SoundId::BODY_FALL_LIGHT, SoundVolume::BODY_FALL_LIGHT);
		}

		// HPバーを空にする
		m_hpBarRender.SetScale(Vector3(0.001f, 1.0f, 1.0f));
		m_hpBarBackRender.Update();
		m_hpBarRender.Update();

		m_modelRender.PlayAnimation(enPlayerClip_Death);
		m_modelRender.Update();
		return;
	}

	// ゲームクリア後は操作・射撃を止めて待機させる
	if (m_isGameClear)
	{
		if (m_aim != nullptr)
		{
			m_aim->SetVisible(false);
		}
		m_modelRender.PlayAnimation(enPlayerClip_Idle);
		m_modelRender.Update();
		return;
	}

	// 銃口の光をプレイヤーに追従させる
	for (size_t i = 0; i < g_muzzleFlashes.size();)
	{
		g_muzzleFlashes[i].timer -= 1.0f / 60.0f;
		if (g_muzzleFlashes[i].timer <= 0.0f)
		{
			g_muzzleFlashes.erase(g_muzzleFlashes.begin() + i);
		}
		else
		{
			g_muzzleFlashes[i].emitter->SetPosition(position + g_muzzleFlashes[i].offset);
			i++;
		}
	}

	// 回復エフェクトをプレイヤーに追従させる
	// （名前で探すので、エフェクトが先に消えていても安全）
	if (g_isHealEffectFollowing)
	{
		g_healEffectTimer -= 1.0f / 60.0f;
		EffectEmitter* healEffect = FindGO<EffectEmitter>(HEAL_EFFECT_NAME);
		if (g_healEffectTimer <= 0.0f || healEffect == nullptr)
		{
			g_isHealEffectFollowing = false;
		}
		else
		{
			healEffect->SetPosition(Vector3(position.x, position.y + HEAL_EFFECT_HEIGHT, position.z));
		}
	}

	// 構え：マウスの右クリック、またはコントローラーの左トリガー（LT）
	m_isAiming =
		(GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0 ||
		g_pad[0]->IsPress(enButtonLB2);

	// 左Ctrlキー、またはコントローラーの左スティック押し込み（L3）を押している間しゃがむ（地上にいて、倒れていないときだけ）
	m_isCrouching =
		((GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0 || g_pad[0]->IsPress(enButtonLB3)) &&
		characterController.IsOnGround() &&
		m_heavyHitTimer <= 0.0f;

	// 照準の表示・非表示
	if (m_aim != nullptr)
	{
		m_aim->SetVisible(m_isAiming);
	}

	//移動処理
	Move();
	// 無敵時間を更新
	if (m_invincibleTimer > 0.0f)
	{
		m_invincibleTimer -= 1.0f / 60.0f;
	}

	//回転処理
	Rotation();
	// 射撃間隔を更新
	if (m_shootCooldown > 0.0f)
	{
		m_shootCooldown -= 1.0f / 60.0f;

		if (m_shootCooldown < 0.0f)
		{
			m_shootCooldown = 0.0f;
		}
	}

	// リロード処理
	Reload();
	UpdateReload();
	// 射撃処理
	Shoot();
	//ステート管理
	ManageState();
	// 弾数とリロードの表示は、AmmoHud（画像）に任せる
	AmmoHud* ammoHud = FindGO<AmmoHud>("ammoHud");
	if (ammoHud != nullptr)
	{
		ammoHud->Set(m_ammo, m_maxAmmo, m_isReloading);
	}
	m_ammoFontRender.SetText(L"");
	m_reloadFontRender.SetText(L"");

	// HPバーの長さを更新
	float hpRate = (float)m_hp / m_maxHp;

	m_hpBarRender.SetScale(
		Vector3(hpRate, 1.0f, 1.0f)
	);

	// HP残量に応じてバーの色を変更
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

	// 射撃・被弾アニメーションの残り時間を減らす
	if (m_fireAnimTimer > 0.0f)
	{
		m_fireAnimTimer -= 1.0f / 60.0f;
	}
	if (m_hitAnimTimer > 0.0f)
	{
		m_hitAnimTimer -= 1.0f / 60.0f;
	}
	if (m_heavyHitTimer > 0.0f)
	{
		m_heavyHitTimer -= 1.0f / 60.0f;
	}

	// 状態に合わせてアニメーションを再生
	PlayAnimationByState();

	//絵描きさんの更新処理
	m_modelRender.Update();
}

void Player::PlayAnimationByState()
{
	bool isMoving = fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f;
	int clip = enPlayerClip_Idle;

	if (m_heavyHitTimer > 0.0f)
	{
		clip = enPlayerClip_HitHeavy;
	}
	else if (m_isReloading)
	{
		clip = enPlayerClip_Reload;
	}
	else if (m_hitAnimTimer > 0.0f)
	{
		clip = enPlayerClip_Hit;
	}
	else if (m_isCrouching)
	{
		// しゃがみ中は射撃中もしゃがみの構えのまま
		clip = isMoving ? enPlayerClip_CrouchWalk : enPlayerClip_CrouchIdle;
	}
	else if (m_fireAnimTimer > 0.0f)
	{
		if (isMoving)
		{
			clip = enPlayerClip_RunFire;
		}
		else if (m_isAiming)
		{
			clip = enPlayerClip_FireAim;
		}
		else
		{
			clip = enPlayerClip_FireHip;
		}
	}
	else if (isMoving)
	{
		clip = GetMoveClip();
	}
	else if (m_isAiming)
	{
		clip = enPlayerClip_AimIdle;
	}

	m_modelRender.PlayAnimation(clip);

	UpdateFootstep(clip);
}

// 歩き・走りのアニメーションで、足が地面に着く瞬間に足音を鳴らす
void Player::UpdateFootstep(int clip)
{
	const FootstepTiming timings[] = {
		{ enPlayerClip_Walk,       1.667f, 0.50f, 1.33f, SoundVolume::FOOTSTEP_WALK },
		{ enPlayerClip_Run,        0.700f, 0.17f, 0.53f, SoundVolume::FOOTSTEP_RUN },
		{ enPlayerClip_RunFire,    0.700f, 0.17f, 0.53f, SoundVolume::FOOTSTEP_RUN },
		{ enPlayerClip_CrouchWalk, 1.667f, 0.37f, 1.20f, SoundVolume::FOOTSTEP_CROUCH },
		{ enPlayerClip_WalkBack,   1.267f, 0.20f, 0.83f, SoundVolume::FOOTSTEP_WALK },
		{ enPlayerClip_WalkLeft,   1.267f, 0.43f, 1.07f, SoundVolume::FOOTSTEP_WALK },
		{ enPlayerClip_WalkRight,  1.267f, 0.27f, 0.90f, SoundVolume::FOOTSTEP_WALK },
		{ enPlayerClip_RunBack,    0.700f, 0.20f, 0.55f, SoundVolume::FOOTSTEP_RUN },
		{ enPlayerClip_RunLeft,    0.700f, 0.23f, 0.58f, SoundVolume::FOOTSTEP_RUN },
		{ enPlayerClip_RunRight,   0.733f, 0.20f, 0.57f, SoundVolume::FOOTSTEP_RUN },
	};

	const FootstepTiming* timing = nullptr;
	for (const FootstepTiming& t : timings)
	{
		if (t.clip == clip)
		{
			timing = &t;
			break;
		}
	}

	// 歩き・走り以外、または空中のときは鳴らさない
	if (timing == nullptr || !characterController.IsOnGround())
	{
		m_footClip = -1;
		return;
	}

	// アニメーションが切り替わったら、最初から数え直す
	if (m_footClip != clip)
	{
		m_footClip = clip;
		m_footTimer = 0.0f;
	}

	const float deltaTime = 1.0f / 60.0f;
	const float previous = m_footTimer;
	m_footTimer += deltaTime;

	bool wrapped = false;
	if (m_footTimer >= timing->duration)
	{
		m_footTimer -= timing->duration;
		wrapped = true;
	}

	const float times[2] = { timing->first, timing->second };
	for (float t : times)
	{
		bool crossed = wrapped
			? (t > previous || t <= m_footTimer)
			: (t > previous && t <= m_footTimer);

		if (crossed)
		{
			int index = rand() % SoundId::FOOTSTEP_COUNT;
			float pitch = 0.95f + (rand() % 11) * 0.01f;
			PlaySE(SoundId::FOOTSTEP_FIRST + index, timing->volume, pitch);
		}
	}
}

// 移動の向きに合った歩き・走りのアニメーションを選ぶ
// 通常時は移動方向を向くので、前向きのアニメーションになる
// エイム中はカメラの方向を向いたまま動くので、前後左右で切り替える
int Player::GetMoveClip() const
{
	if (!m_isAiming)
	{
		return m_isDash ? enPlayerClip_Run : enPlayerClip_Walk;
	}

	Vector3 move(moveSpeed.x, 0.0f, moveSpeed.z);
	move.Normalize();

	// 向いている方向と、その左側の方向
	const Vector3 forward = m_facing;
	const Vector3 left(forward.z, 0.0f, -forward.x);

	const float forwardDot = move.Dot(forward);
	const float leftDot = move.Dot(left);

	if (forwardDot >= 0.5f)
	{
		return m_isDash ? enPlayerClip_Run : enPlayerClip_Walk;
	}
	if (forwardDot <= -0.5f)
	{
		return m_isDash ? enPlayerClip_RunBack : enPlayerClip_WalkBack;
	}
	if (leftDot > 0.0f)
	{
		return m_isDash ? enPlayerClip_RunLeft : enPlayerClip_WalkLeft;
	}
	return m_isDash ? enPlayerClip_RunRight : enPlayerClip_WalkRight;
}

void Player::Move()
{
	//xzの移動速度を0.0fにする
	moveSpeed.x = 0.0f;
	moveSpeed.z = 0.0f;

	//左スティックの入力量を取得
	Vector3 stickL;
	stickL.x = g_pad[0]->GetLStickXF();
	stickL.y = g_pad[0]->GetLStickYF();
	//カメラの前方向と右方向のベクトルを持ってくる
	Vector3 forward = g_camera3D->GetForward();
	Vector3 right = g_camera3D->GetRight();

	//y方向には移動させない
	forward.y = 0.0f;
	right.y = 0.0f;

	// 移動速度
	float speed = 400.0f;
	m_isDash = false;

	// ダッシュ（コントローラーBボタンまたは左Shiftキー）
	if (g_pad[0]->IsPress(enButtonB) ||
		(GetAsyncKeyState(VK_LSHIFT) & 0x8000))
	{
		speed = 800.0f;
		m_isDash = true;
	}

	// しゃがみ中は移動速度を落とす
	if (m_isCrouching)
	{
		speed = CROUCH_MOVE_SPEED;
		m_isDash = false;
	}

	// 倒れている間・リロード中・被弾でよろけている間は歩いたり走ったりできない
	if (m_heavyHitTimer > 0.0f || m_isReloading || m_hitAnimTimer > 0.0f)
	{
		stickL.x = 0.0f;
		stickL.y = 0.0f;
		m_isDash = false;
	}

	// スティック入力を移動速度に変換
	right *= stickL.x * speed;
	forward *= stickL.y * speed;

	moveSpeed.x += right.x + forward.x;
	moveSpeed.z += right.z + forward.z;

	//地面に付いていたら
	if (characterController.IsOnGround())
	{
		//重力を無くす
		moveSpeed.y = 0.0f;
		//Aボタンが押されたら
		if (g_pad[0]->IsTrigger(enButtonA))
		{
			//ジャンプさせる
			if (m_heavyHitTimer <= 0.0f && m_hitAnimTimer <= 0.0f && !m_isCrouching)
			{
				moveSpeed.y = 350.0f;
			}
		}
	}
	//地面に付いていなかったら
	else
	{
		//重力を発生させる
		moveSpeed.y -= 4.5f;
	}

	// 動ける範囲の外へは進めない
	PlayerArea::LimitSpeed(position, moveSpeed, 1.0f / 60.0f);

	//キャラクターコントローラーを使って座標を移動させる
	position = characterController.Execute(moveSpeed, 1.0f / 60.0f);

	//絵描きさんに座標を教える
	m_modelRender.SetPosition(position);
}

void Player::Rotation()
{
	if (m_isAiming && m_gameCamera != nullptr)
	{
		// エイム中はカメラの水平方向を向く
		Vector3 direction = m_gameCamera->GetCameraDirection();
		direction.y = 0.0f;
		direction.Normalize();

		m_facing = direction;

		rotation.SetRotationYFromDirectionXZ(direction);

		m_modelRender.SetRotation(rotation);
	}
	else if (fabsf(moveSpeed.x) >= 0.001f ||
		fabsf(moveSpeed.z) >= 0.001f)
	{
		// 通常時は移動方向を向く
		m_facing = Vector3(moveSpeed.x, 0.0f, moveSpeed.z);
		m_facing.Normalize();

		rotation.SetRotationYFromDirectionXZ(moveSpeed);

		m_modelRender.SetRotation(rotation);
	}
}

void Player::ManageState()
{
	//地面に付いていなかったら
	if (characterController.IsOnGround() == false)
	{
		//ステートを1(ジャンプ中)にする
		playerState = 1;
		//ここでManageState関数の処理を終わらせる
		return;
	}

	//地面に付いていたら
	//xかzの移動速度があったら(スティックの入力があったら)
	if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		//ステートを2(歩き)にする
		playerState = 2;
	}
	//xとzの移動速度が無かったら(スティックの入力が無かったら)
	else
	{
		//ステートを0(待機)にする
		playerState = 0;
	}
}

void Player::Shoot()
{
	// 倒れている間・被弾でよろけている間は撃てない
	if (m_heavyHitTimer > 0.0f || m_hitAnimTimer > 0.0f)
	{
		return;
	}

	// リロード中は射撃できない
	if (m_isReloading)
	{
		return;
	}

	// 右トリガー（RT）・Xボタンまたはマウス左クリックで射撃
	bool isShooting =
		g_pad[0]->IsPress(enButtonRB2) ||
		g_pad[0]->IsPress(enButtonX) ||
		(GetAsyncKeyState(VK_LBUTTON) & 0x8000);

	if (!isShooting)
	{
		return;
	}

	if (m_shootCooldown > 0.0f)
	{
		return;
	}

	// 弾が無いときは空撃ちの音だけ鳴らす
	if (m_ammo <= 0)
	{
		PlaySE(SoundId::PLAYER_DRYFIRE, SoundVolume::PLAYER_DRYFIRE);
		m_shootCooldown = 0.4f;
		return;
	}

	// 次の射撃まで0.2秒待つ
	m_shootCooldown = 0.2f;
	// 射撃アニメーションを少しの間続ける
	m_fireAnimTimer = 0.3f;

	// 弾数を1発消費
	m_ammo--;

	// 発射音
	PlaySE(SoundId::PLAYER_SHOOT, SoundVolume::PLAYER_SHOOT, SoundPitch::PLAYER_SHOOT);

	// 銃口の位置（プレイヤーの向きの前方）
	Vector3 forward;
	forward.Set(0.0f, 0.0f, 1.0f);
	rotation.Apply(forward);
	forward.y = 0.0f;
	forward.Normalize();

	Vector3 bulletPosition = position;
	bulletPosition.y += m_isCrouching ? MUZZLE_HEIGHT_CROUCH : MUZZLE_HEIGHT;
	bulletPosition += forward * MUZZLE_FORWARD;

	// 銃口の光
	EffectEmitter* muzzleFlash = PlayEffect(EffectId::MUZZLE_FLASH, bulletPosition);
	if (muzzleFlash != nullptr)
	{
		g_muzzleFlashes.push_back({ muzzleFlash, bulletPosition - position, MUZZLE_FLASH_FOLLOW_TIME });
	}

	// 弾の発射方向
	Vector3 direction;

	if (m_isAiming && m_gameCamera != nullptr)
	{
		// 画面中央（カメラの視線）
		Vector3 camPos = g_camera3D->GetPosition();
		Vector3 camDir = m_gameCamera->GetCameraDirection();
		camDir.Normalize();

		// 視線の先の点。壁などに当たればその点にする
		const float AIM_RANGE = 5000.0f;
		Vector3 aimPoint = camPos + camDir * AIM_RANGE;

		Vector3 hitPos;
		if (PhysicsWorld::GetInstance()->RayTest(camPos, aimPoint, hitPos))
		{
			aimPoint = hitPos;
		}

		// 銃口から狙い先へ撃つ
		direction = aimPoint - bulletPosition;

		// 狙い先が近すぎる、または後ろ側ならカメラの正面を使う
		if (direction.Length() < 50.0f || direction.Dot(camDir) <= 0.0f)
		{
			direction = camDir;
		}
	}
	else
	{
		// 通常時はプレイヤーの向いている方向に発射
		direction = forward;
	}

	direction.Normalize();

	// 弾プールから未使用の弾を探す
	for (int i = 0; i < BULLET_POOL_SIZE; i++)
	{
		if (!m_bulletPool[i]->IsActive())
		{
			// 弾を発射
			m_bulletPool[i]->Activate(
				bulletPosition,
				direction,
				bulletPosition,
				direction
			);

			break;
		}
	}
}

void Player::RecoverAmmo(int amount)
{
	m_ammo += amount;

	// 最大弾数を超えないようにする
	if (m_ammo > m_maxAmmo)
	{
		m_ammo = m_maxAmmo;
	}
}

void Player::Reload()
{
	// 倒れている間・被弾でよろけている間はリロードできない
	if (m_heavyHitTimer > 0.0f || m_hitAnimTimer > 0.0f)
	{
		return;
	}

	// RキーまたはYボタンでリロード
	bool isReloadButton =
		(GetAsyncKeyState('R') & 0x8000) ||
		g_pad[0]->IsTrigger(enButtonY);

	if (!isReloadButton)
	{
		return;
	}

	// すでにリロード中なら何もしない
	if (m_isReloading)
	{
		return;
	}

	// 弾が満タンならリロードしない
	if (m_ammo >= m_maxAmmo)
	{
		return;
	}

	// リロード開始
	m_isReloading = true;
	m_reloadTimer = m_reloadTime;

	// リロード音は UpdateReload で、アニメーションに合わせて2回鳴らす
	m_reloadOutSEPlayed = false;
	m_reloadInSEPlayed = false;

	OutputDebugStringA("Reload Start!\n");
}

void Player::UpdateReload()
{
	if (!m_isReloading)
	{
		return;
	}

	m_reloadTimer -= 1.0f / 60.0f;

	// リロード開始からの経過時間
	const float elapsed = m_reloadTime - m_reloadTimer;

	// マガジンを抜く音（約0.75秒）
	if (!m_reloadOutSEPlayed && elapsed >= RELOAD_SE_OUT_TIME)
	{
		m_reloadOutSEPlayed = true;
		PlaySE(SoundId::PLAYER_RELOAD_OUT, SoundVolume::PLAYER_RELOAD_OUT);
	}

	// マガジンを入れる音（約1.95秒）
	if (!m_reloadInSEPlayed && elapsed >= RELOAD_SE_IN_TIME)
	{
		m_reloadInSEPlayed = true;
		PlaySE(SoundId::PLAYER_RELOAD_IN, SoundVolume::PLAYER_RELOAD_IN);
	}

	if (m_reloadTimer <= 0.0f)
	{
		m_reloadTimer = 0.0f;

		// 弾を満タンにする
		m_ammo = m_maxAmmo;

		// リロード終了
		m_isReloading = false;

		OutputDebugStringA("Reload Complete!\n");
	}
}

void Player::Heal(int amount)
{
	if (m_isGameOver)
	{
		return;
	}

	m_hp += amount;
	if (m_hp > m_maxHp)
	{
		m_hp = m_maxHp;
	}

	// 回復エフェクト（移動してもついてくる）
	g_isHealEffectFollowing = PlayEffect(EffectId::HEAL, Vector3(position.x, position.y + HEAL_EFFECT_HEIGHT, position.z), 1.0f, HEAL_EFFECT_NAME) != nullptr;
	g_healEffectTimer = HEAL_EFFECT_FOLLOW_TIME;
	SceneSound::PlayEffect(SceneSound::enSound_Heal);
}

void Player::TakeDamage(int damage, float invincibleTime, bool isHeavy)
{
	// ゲームオーバーならダメージを受けない
	if (m_isGameOver)
	{
		return;
	}

	// 無敵時間中ならダメージを受けない
	if (m_invincibleTimer > 0.0f)
	{
		return;
	}

	// HPを減らす
	m_hp -= damage;

	// HPが0以下になったら
	if (m_hp <= 0)
	{
		m_hp = 0;
		m_isGameOver = true;
	}
	else
	{
		// 命中後、指定した時間だけ無敵にする（通常は1秒）
		m_invincibleTimer = invincibleTime;

		if (isHeavy)
		{
			// 大ダメージ：倒れて起き上がるまで操作不能。起き上がるまで無敵にする
			m_heavyHitTimer = HEAVY_HIT_TIME;
			m_isReloading = false;
			m_fireAnimTimer = 0.0f;
			m_hitAnimTimer = 0.0f;
			if (m_invincibleTimer < HEAVY_HIT_TIME + 0.3f)
			{
				m_invincibleTimer = HEAVY_HIT_TIME + 0.3f;
			}
		}
		// 無敵時間のある被弾だけ被弾アニメーションを再生する（連続ヒットで固まらないように）
		else if (invincibleTime > 0.0f)
		{
			m_hitAnimTimer = HIT_ANIM_TIME;
		}
	}

	// ゲームオーバー表示用ログ
	if (m_isGameOver)
	{
		OutputDebugStringA("GAME OVER!\n");
	}
}

void Player::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);

	// 弾数を描画
	m_ammoFontRender.Draw(rc);

	// リロード表示
	m_reloadFontRender.Draw(rc);

	// HPバーの背景を描画
	m_hpBarBackRender.Draw(rc);

	// HPバーを描画
	m_hpBarRender.Draw(rc);
}