#pragma once
#include "Player.h"

// 倒れた敵の体の中を、プレイヤーが通り抜けないようにする。
// プレイヤーが敵の中心から radius 以内にいたら、外側へ押し出す。
inline void PushPlayerOutOfCorpse(Player* player, const Vector3& corpsePosition, float radius)
{
	if (player == nullptr)
	{
		return;
	}

	Vector3 diff = player->position - corpsePosition;
	diff.y = 0.0f;
	float distance = diff.Length();
	if (distance >= radius)
	{
		return;
	}

	// ちょうど重なっているときは、適当な向き（+X）へ押し出す
	if (distance < 0.001f)
	{
		diff = Vector3(1.0f, 0.0f, 0.0f);
	}
	else
	{
		diff /= distance;
	}

	Vector3 pushed = corpsePosition + diff * radius;
	pushed.y = player->position.y;
	player->position = pushed;
	player->characterController.SetPosition(pushed);
}