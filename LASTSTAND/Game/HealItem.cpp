#include "stdafx.h"
#include "HealItem.h"
#include "Player.h"
#include "Damage.h"
#include "EffectId.h"
#include <stdlib.h>
#include <math.h>

namespace
{
	const float PICKUP_RADIUS = 120.0f;		// 拾える距離
	const float LIFE_TIME = 30.0f;			// 拾われなかったら消えるまでの時間
	const float FLOAT_HEIGHT = 40.0f;		// 地面からの高さ
	const float SPIN_SPEED = 120.0f;		// 回転速度（度/秒）
}

void HealItem::TrySpawn(const Vector3& position, int percent)
{
	if ((rand() % 100) >= percent)
	{
		return;
	}

	HealItem* item = NewGO<HealItem>(0, "healItem");
	item->SetPosition(position);
}

bool HealItem::Start()
{
	m_player = FindGO<Player>("player");

	m_modelRender.Init("Assets/modelData/healitem/medkit.tkm");
	m_modelRender.SetPosition(Vector3(m_position.x, m_position.y + FLOAT_HEIGHT, m_position.z));
	m_modelRender.Update();

	return true;
}

void HealItem::Update()
{
	const float deltaTime = 1.0f / 60.0f;
	m_time += deltaTime;

	// 一定時間で消える
	if (m_time >= LIFE_TIME)
	{
		DeleteGO(this);
		return;
	}

	// 回転しながら上下にゆれる
	Quaternion rot;
	rot.SetRotationDeg(Vector3::AxisY, m_time * SPIN_SPEED);
	float bob = sinf(m_time * 3.0f) * 8.0f;

	m_modelRender.SetRotation(rot);
	m_modelRender.SetPosition(Vector3(m_position.x, m_position.y + FLOAT_HEIGHT + bob, m_position.z));
	m_modelRender.Update();

	// プレイヤーが近づいたら回復して消える
	if (m_player == nullptr || m_player->IsGameOver())
	{
		return;
	}

	Vector3 diff = m_player->position - m_position;
	diff.y = 0.0f;
	if (diff.Length() < PICKUP_RADIUS)
	{
		m_player->Heal(Damage::HEAL_AMOUNT);
		PlayEffect(EffectId::HEAL, Vector3(m_player->position.x, m_player->position.y + 80.0f, m_player->position.z));
		DeleteGO(this);
	}
}

void HealItem::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}
