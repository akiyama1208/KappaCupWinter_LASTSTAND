#include "stdafx.h"
#include "Player.h"
#include "Bullet.h"
#include "Enemy.h"
#include "Enemy2.h"
#include "Boss.h"
#include "Aim.h"
#include "GameCamera.h"
#include "physics/Physics.h"
#include <stdio.h>
#include <Windows.h>

Player::Player()
{
	//アニメーションクリップをロードする
	/*animationClips[enAnimationClip_Idle].Load("Assets/animData/idle.tka");
	animationClips[enAnimationClip_Idle].SetLoopFlag(true);
	animationClips[enAnimationClip_Run].Load("Assets/animData/run.tka");
	animationClips[enAnimationClip_Run].SetLoopFlag(true);
	animationClips[enAnimationClip_Jump].Load("Assets/animData/jump.tka");
	animationClips[enAnimationClip_Jump].SetLoopFlag(false);*/
	//ユニティちゃんのモデルを読み込む
	m_modelRender.Init("Assets/modelData/navy_soldier_tkm/norml.tkm");//, animationClips, enAnimationClip_Num, enModelUpAxisY);
	// 初期位置
	position = Vector3(0.0f, 0.0f, 0.0f);
	//キャラコンを初期化する
	characterController.Init(40.0f, 75.0f, position);
	// 弾数表示の位置
	m_ammoFontRender.SetPosition(Vector3(400.0f, -300.0f, 0.0f));
	// リロード表示の位置
	m_reloadFontRender.SetPosition(Vector3(400.0f, -250.0f, 0.0f));
	m_reloadFontRender.SetText(L"");
	// HPバーの背景
	m_hpBarBackRender.Init("Assets/sprite/white.dds", 400.0f, 30.0f);
	m_hpBarBackRender.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBarBackRender.SetPosition(Vector3(-900.0f, 480.0f, 0.0f));
	// 背景を灰色にする
	m_hpBarBackRender.SetMulColor(Vector4(0.3f, 0.3f, 0.3f, 1.0f));
	// HPバー本体
	m_hpBarRender.Init("Assets/sprite/white.dds", 400.0f, 30.0f);
	m_hpBarRender.SetPivot(Vector2(0.0f, 0.5f));
	m_hpBarRender.SetPosition(Vector3(-900.0f, 480.0f, 0.0f));
	// HPバーを緑色にする
	m_hpBarRender.SetMulColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));

	// 銃のモデルを読み込む
	m_gunModelRender.Init("Assets/modelData/gun/ARGun.tkm");
}

bool Player::Start()
{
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
		return;
	}

	// マウスの右クリック判定
	m_isAiming = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;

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

	// 敵との接触判定
	CheckEnemyCollision();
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
	//アニメーションの再生
	/*PlayAnimation();*/
	// 弾数表示を更新
	wchar_t ammoText[64];
	swprintf_s(
		ammoText,
		64,
		L"AMMO: %d / %d",
		m_ammo,
		m_maxAmmo
	);
	m_ammoFontRender.SetText(ammoText);

	// リロード表示を更新
	if (m_isReloading)
	{
		m_reloadFontRender.SetText(L"RELOADING...");
	}
	else
	{
		m_reloadFontRender.SetText(L"");
	}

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

	// 銃の位置をプレイヤーに合わせる
	Vector3 gunPosition = position;
	gunPosition.x += 20.0f;
	gunPosition.y += 100.0f;

	m_gunModelRender.SetPosition(gunPosition);
	m_gunModelRender.SetRotation(rotation);
	m_gunModelRender.Update();

	//絵描きさんの更新処理
	m_modelRender.Update();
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

	// ダッシュ（コントローラーBボタンまたは左Shiftキー）
	if (g_pad[0]->IsPress(enButtonB) ||
		(GetAsyncKeyState(VK_LSHIFT) & 0x8000))
	{
		speed = 800.0f;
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
			moveSpeed.y = 350.0f;
		}
	}
	//地面に付いていなかったら
	else
	{
		//重力を発生させる
		moveSpeed.y -= 4.5f;
	}

	//キャラクターコントローラーを使って座標を移動させる
	position = characterController.Execute(moveSpeed, 1.0f / 60.0f);

	//絵描きさんに座標を教える
	m_modelRender.SetPosition(position);
}

void Player::Rotation()
{
	//xかzの移動速度があったら(スティックの入力があったら)
	if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		//キャラクターの方向を変える
		rotation.SetRotationYFromDirectionXZ(moveSpeed);
		//絵描きさんに回転を教える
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

//void Player::PlayAnimation()
//{
//	switch (playerState)
//	{
//	case 0:
//		m_modelRender.PlayAnimation(enAnimationClip_Idle);
//		break;
//	case 1:
//		m_modelRender.PlayAnimation(enAnimationClip_Jump);
//		break;
//	case 2:
//		m_modelRender.PlayAnimation(enAnimationClip_Run);
//		break;
//	}
//}

void Player::Shoot()
{
	printf("Shoot Called\n");

	// リロード中は射撃できない
	if (m_isReloading)
	{
		return;
	}

	// Xボタンまたはマウス左クリックで射撃
	bool isShooting =
		g_pad[0]->IsPress(enButtonX) ||
		(GetAsyncKeyState(VK_LBUTTON) & 0x8000);

	if (!isShooting)
	{
		return;
	}

	if (m_ammo <= 0)
	{
		return;
	}

	if (m_shootCooldown > 0.0f)
	{
		return;
	}

	// 未使用の弾を探す
	Bullet* bullet = nullptr;

	for (int i = 0; i < BULLET_POOL_SIZE; i++)
	{
		if (m_bulletPool[i] != nullptr &&
			m_bulletPool[i]->IsActive() == false)
		{
			bullet = m_bulletPool[i];
			break;
		}
	}

	if (bullet == nullptr)
	{
		return;
	}

	// 弾の発射位置
	Vector3 bulletPosition = position;
	bulletPosition.y += 60.0f;

	Vector3 direction;

	if (m_isAiming && m_gameCamera != nullptr)
	{
		Vector3 cameraPosition = m_gameCamera->GetCameraPosition();
		Vector3 cameraDirection = g_camera3D->GetForward();
		cameraDirection.Normalize();

		// 最も近い敵までの距離
		float nearestDistance = 10000.0f;
		
		// 照準の基本目標地点
		Vector3 aimPoint = cameraPosition + cameraDirection * 10000.0f;

		// Enemy1
		Enemy* enemy = FindGO<Enemy>("enemy");

		if (enemy != nullptr)
		{
			Vector3 enemyPosition = enemy->GetPosition();
			enemyPosition.y += 100.0f;

			Vector3 toEnemy = enemyPosition - cameraPosition;
			float distance = toEnemy.Dot(cameraDirection);

			if (distance > 0.0f && distance < nearestDistance)
			{
				Vector3 closestPosition =
					cameraPosition + cameraDirection * distance;

				if ((enemyPosition - closestPosition).Length() < 125.0f)
				{
					nearestDistance = distance;
					aimPoint = closestPosition;
				}
			}
		}

		// Enemy2
		Enemy* enemy2 = FindGO<Enemy>("enemy2");

		if (enemy2 != nullptr)
		{
			Vector3 enemyPosition = enemy2->GetPosition();
			enemyPosition.y += 100.0f;

			Vector3 toEnemy = enemyPosition - cameraPosition;
			float distance = toEnemy.Dot(cameraDirection);

			if (distance > 0.0f && distance < nearestDistance)
			{
				Vector3 closestPosition =
					cameraPosition + cameraDirection * distance;

				if ((enemyPosition - closestPosition).Length() < 125.0f)
				{
					nearestDistance = distance;
					aimPoint = closestPosition;
				}
			}
		}

		// Enemy3
		Enemy* enemy3 = FindGO<Enemy>("enemy3");

		if (enemy3 != nullptr)
		{
			Vector3 enemyPosition = enemy3->GetPosition();
			enemyPosition.y += 100.0f;

			Vector3 toEnemy = enemyPosition - cameraPosition;
			float distance = toEnemy.Dot(cameraDirection);

			if (distance > 0.0f && distance < nearestDistance)
			{
				Vector3 closestPosition =
					cameraPosition + cameraDirection * distance;

				if ((enemyPosition - closestPosition).Length() < 125.0f)
				{
					nearestDistance = distance;
					aimPoint = closestPosition;
				}
			}
		}

		// Boss
		Boss* boss = FindGO<Boss>("boss");

		if (boss != nullptr)
		{
			Vector3 bossPosition = boss->GetPosition();
			bossPosition.y += 100.0f;

			Vector3 toBoss = bossPosition - cameraPosition;
			float distance = toBoss.Dot(cameraDirection);

			if (distance > 0.0f && distance < nearestDistance)
			{
				Vector3 closestPosition =
					cameraPosition + cameraDirection * distance;

				if ((bossPosition - closestPosition).Length() < 125.0f)
				{
					nearestDistance = distance;
					aimPoint = closestPosition;
				}
			}
		}

		// 弾の発射位置から目標地点へ向ける
		direction = aimPoint - bulletPosition;
		direction.Normalize();
	}

	else
	{
		direction = Vector3::AxisZ;
		rotation.Apply(direction);
		direction.y = 0.0f;
		direction.Normalize();
	}

	bulletPosition += direction * 100.0f;

	// 弾を再利用
	Vector3 aimOrigin = bulletPosition;
	Vector3 aimDirection = direction;

	if (m_isAiming && m_gameCamera != nullptr)
	{
		aimOrigin = m_gameCamera->GetCameraPosition();
		aimDirection = g_camera3D->GetForward();
		aimDirection.Normalize();
	}

	bullet->Activate(
		bulletPosition,
		direction,
		aimOrigin,
		aimDirection);

	m_shootCooldown = 0.2f;
	m_ammo--;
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

	OutputDebugStringA("Reload Start!\n");
}

void Player::UpdateReload()
{
	if (!m_isReloading)
	{
		return;
	}

	m_reloadTimer -= 1.0f / 60.0f;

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

void Player::CheckEnemyCollision()
{
	Enemy* enemy = FindGO<Enemy>("enemy");

	if (enemy == nullptr)
	{
		return;
	}

	Vector3 distance = enemy->GetPosition() - position;
	distance.y = 0.0f;

	if (distance.Length() < 300.0f)
	{
		TakeDamage(25);
	}
}

void Player::TakeDamage(int damage)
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
		// 1秒間無敵にする
		m_invincibleTimer = 1.0f;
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

	// 銃を描画
	m_gunModelRender.Draw(rc);

	// 弾数を描画
	m_ammoFontRender.Draw(rc);

	// リロード表示
	m_reloadFontRender.Draw(rc);

	// HPバーの背景を描画
	m_hpBarBackRender.Draw(rc);

	// HPバーを描画
	m_hpBarRender.Draw(rc);
}