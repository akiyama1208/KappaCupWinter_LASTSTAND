#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"
#include <Windows.h>
#include "system/system.h"

namespace
{
	const float STICK_DEAD_ZONE = 0.15f;		// この値より小さい傾きは無視する
	const float STICK_SENSITIVITY = 2.5f;		// 右スティックの回転の速さ（1フレームあたりの角度）
	const float STICK_SENSITIVITY_AIM = 1.5f;	// 構えている間の回転の速さ
}

GameCamera::GameCamera()
{
}

GameCamera::~GameCamera()
{
	while (ShowCursor(TRUE) < 0)
	{
	}
}

bool GameCamera::Start()
{
	// 注視点から視点までのベクトルを設定
	m_toCameraPos.Set(-250.0f, 125.0f, 75.0f);

	// プレイヤーのインスタンスを探す
	m_player = FindGO<Player>("player");

	// カメラのニアクリップとファークリップを設定
	g_camera3D->SetNear(30.0f);
	g_camera3D->SetFar(10000.0f);

	// カーソルを確実に非表示にする
	while (ShowCursor(FALSE) >= 0)
	{
	}

	return true;
}

void GameCamera::Update()
{
	// F1キーでマウス操作を切り替える
	bool isF1Pressed =
		(GetAsyncKeyState(VK_F1) & 0x8000) != 0;

	if (isF1Pressed && !m_wasF1Pressed)
	{
		m_isMouseControlEnabled = !m_isMouseControlEnabled;

		if (m_isMouseControlEnabled)
		{
			// カーソルを非表示にする
			while (ShowCursor(FALSE) >= 0)
			{
			}
		}
		else
		{
			// カーソルを表示する
			while (ShowCursor(TRUE) < 0)
			{
			}
		}
	}

	m_wasF1Pressed = isF1Pressed;

	if (!m_isCameraActive)
	{
		return;
	}

	// ゲームオーバー・クリア中はカメラ操作しない
	if (m_player->IsGameOver())
	{
		return;
	}

	// 注視点を計算する
	Vector3 target = m_player->position;

	// プレイヤーの足元から少し上を注視点とする
	target.y += 100.0f;

	Vector3 toCameraPosOld = m_toCameraPos;

	// マウス操作が有効な場合だけカメラを回転させる
	if (m_isMouseControlEnabled)
	{
		// ゲームウィンドウの中央座標を取得
		RECT rect;
		GetClientRect(g_hWnd, &rect);

		POINT centerPos;
		centerPos.x = (rect.right - rect.left) / 2;
		centerPos.y = (rect.bottom - rect.top) / 2;

		// クライアント座標から画面座標に変換
		ClientToScreen(g_hWnd, &centerPos);

		// マウスの現在位置を取得
		POINT currentMousePos;
		GetCursorPos(&currentMousePos);

		// 中央からの移動量を計算
		float mouseDeltaX =
			static_cast<float>(currentMousePos.x - centerPos.x);

		float mouseDeltaY =
			static_cast<float>(currentMousePos.y - centerPos.y);

		// マウス移動量をカメラ回転量に変換
		float x = mouseDeltaX * 0.05f;
		float y = -mouseDeltaY * 0.05f;

		// カーソルを中央に戻す
		SetCursorPos(centerPos.x, centerPos.y);

		// Y軸周りの回転
		Quaternion qRot;
		qRot.SetRotationDeg(Vector3::AxisY, 1.0f * x);
		qRot.Apply(m_toCameraPos);

		// X軸周りの回転
		Vector3 axisX;
		axisX.Cross(Vector3::AxisY, m_toCameraPos);
		axisX.Normalize();

		qRot.SetRotationDeg(axisX, 1.3f * y);
		qRot.Apply(m_toCameraPos);
	}

	// コントローラーの右スティックでカメラを回転させる
	{
		float stickX = g_pad[0]->GetRStickXF();
		float stickY = g_pad[0]->GetRStickYF();

		// 小さな傾きは無視する（スティックのぶれ対策）
		if (fabsf(stickX) < STICK_DEAD_ZONE) { stickX = 0.0f; }
		if (fabsf(stickY) < STICK_DEAD_ZONE) { stickY = 0.0f; }

		if (stickX != 0.0f || stickY != 0.0f)
		{
			// 構えている間は、ゆっくり動かす
			float sensitivity = m_player->IsAiming() ? STICK_SENSITIVITY_AIM : STICK_SENSITIVITY;

			float x = stickX * sensitivity;
			float y = stickY * sensitivity;

			// Y軸周りの回転
			Quaternion qRot;
			qRot.SetRotationDeg(Vector3::AxisY, 1.0f * x);
			qRot.Apply(m_toCameraPos);

			// X軸周りの回転
			Vector3 axisX;
			axisX.Cross(Vector3::AxisY, m_toCameraPos);
			axisX.Normalize();

			qRot.SetRotationDeg(axisX, 1.3f * y);
			qRot.Apply(m_toCameraPos);
		}
	}

	// カメラの回転の上限をチェックする
	Vector3 toPosDir = m_toCameraPos;
	toPosDir.Normalize();

	// カメラの上下角度制限
	if (m_player->IsAiming())
	{
		// エイム中は見下ろしすぎないようにする
		if (toPosDir.y < -0.2f || toPosDir.y > 0.5f)
		{
			m_toCameraPos = toCameraPosOld;
		}
	}
	else
	{
		// 通常時の角度制限
		if (toPosDir.y < -0.2f || toPosDir.y > 0.9f)
		{
			m_toCameraPos = toCameraPosOld;
		}
	}

	// カメラ位置を計算する
	Vector3 cameraOffset = m_toCameraPos;

	// エイム中は肩越し視点にする
	if (m_player->IsAiming())
	{
		// カメラの高さを抑える
		cameraOffset.y *= 0.6f;

		// カメラまでの距離を調整
		cameraOffset.Normalize();
		cameraOffset *= 230.0f;

		// プレイヤーの右肩側にカメラを移動
		Vector3 cameraRight;
		cameraRight.Cross(m_toCameraPos, Vector3::AxisY);
		cameraRight.Normalize();

		// 注視点を右にずらす
		target += cameraRight * 120.0f;
	}

	// 実際のカメラ位置を計算する
	Vector3 pos = target + cameraOffset;

	// 実際のカメラ位置と注視点を保存
	m_cameraPosition = pos;
	m_cameraTarget = target;

	// メインカメラに注視点と視点を設定する
	g_camera3D->SetTarget(m_cameraTarget);
	g_camera3D->SetPosition(m_cameraPosition);

	// カメラの更新
	g_camera3D->Update();
}