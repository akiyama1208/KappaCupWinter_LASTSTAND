#pragma once
#include <cmath>
#include "physics/Physics.h"

// 簡単な障害物よけ。
// 1. 先読み：進む先に障害物があれば、あらかじめ左右へ向きを変える。
// 2. 詰まり対策：それでも進めない状態が続いたら、しばらく横へ歩く。
class ObstacleAvoider
{
public:
	// 進みたい向き（水平・正規化済み）を渡すと、障害物をよけた向きを返す
	// position：敵の足元の位置 / radius：敵のカプセルの半径 / maxLook：先読みする最大の距離
	Vector3 Steer(const Vector3& position, const Vector3& direction, float radius, float maxLook)
	{
		// 詰まっているときは、横へ歩く
		m_detouring = false;
		if (m_avoidTimer > 0.0f)
		{
			m_detouring = true;
			const Vector3 side(direction.z * m_side, 0.0f, -direction.x * m_side);
			Vector3 result = direction * FORWARD_RATE + side;
			result.y = 0.0f;
			result.Normalize();
			return result;
		}

		// よけ始めた向きは、しばらく変えない（行ったり来たりを防ぐ）
		if (m_holdTimer > 0.0f)
		{
			const Vector3 held = Rotate(direction, m_holdAngle);
			const float holdLook = (maxLook < LOOK_DISTANCE) ? maxLook : LOOK_DISTANCE;
			if (!WillEnterCarZone(position, held, radius + CAR_MARGIN) &&
				FreeDistance(position, held, radius, holdLook) >= holdLook)
			{
				m_detouring = true;
				return held;
			}
			m_holdTimer = 0.0f;
		}

		const Vector3 carDirection = AvoidCars(position, direction, radius, maxLook + 150.0f);
		if (m_detouring)
		{
			return carDirection;
		}

		const float look = (maxLook < LOOK_DISTANCE) ? maxLook : LOOK_DISTANCE;
		if (look <= 30.0f || FreeDistance(position, direction, radius, look) >= look)
		{
			return direction;
		}

		m_detouring = true;

		// 前がふさがっているので、いちばん先まで空いている向きを選ぶ（正面に近いほど有利）
		const float angles[] = { 30.0f, 60.0f, 90.0f, 120.0f, 150.0f };
		float bestScore = -1.0f;
		float bestAngle = 90.0f * m_side;
		for (int sign = 0; sign < 2; sign++)
		{
			const float s = (sign == 0) ? m_side : -m_side;
			for (float angle : angles)
			{
				const float free = FreeDistance(position, Rotate(direction, angle * s), radius, look);
				const float score = free - angle * 0.8f + ((sign == 0) ? 10.0f : 0.0f);
				if (score > bestScore)
				{
					bestScore = score;
					bestAngle = angle * s;
				}
			}
		}
		m_side = (bestAngle >= 0.0f) ? 1.0f : -1.0f;
		m_holdAngle = bestAngle;
		m_holdTimer = HOLD_TIME;
		return Rotate(direction, bestAngle);
	}


	// 車やドラム缶の近くか（marginは、範囲の外側に足す距離）
	static bool IsNearObstacle(const Vector3& position, float margin, int zoneCount = 1000)
	{
		return IsInCarZone(position, margin, zoneCount);
	}

	// 敵からプレイヤーまでの間に、車があるか
	// プレイヤーのすぐ手前（車の隣にいるとき）は調べないので、
	// 車の隣にいるだけなら false、車の向こう側に回り込まれたときだけ true
	static bool CarBlocksPath(const Vector3& from, const Vector3& to, float margin)
	{
		constexpr float IGNORE_NEAR_TARGET = 200.0f;
		Vector3 diff = to - from;
		diff.y = 0.0f;
		const float length = diff.Length();
		if (length <= IGNORE_NEAR_TARGET)
		{
			return false;
		}
		const float checkLength = length - IGNORE_NEAR_TARGET;
		const int steps = static_cast<int>(checkLength / 40.0f) + 1;
		for (int i = 1; i <= steps; i++)
		{
			const float t = (checkLength * static_cast<float>(i) / static_cast<float>(steps)) / length;
			if (IsInCarZone(from + diff * t, margin, CAR_ZONE_COUNT))
			{
				return true;
			}
		}
		return false;
	}

	// 車の周りには近づかない（敵が車の横で止まるのを防ぐ）
	// 進む先が車の範囲に入るなら、入らない向きへ変える
	Vector3 AvoidCars(const Vector3& position, const Vector3& direction, float radius, float targetDistance)
	{
		const float margin = radius + CAR_MARGIN;

		// 行き先そのものが車の範囲の中なら、よけない（範囲の縁で行ったり来たりするのを防ぐ）
		if (IsInCarZone(position + direction * targetDistance, margin))
		{
			return direction;
		}

		// すでに範囲の中にいるときは、そのまま進ませる（出られなくなるのを防ぐ）
		if (IsInCarZone(position, margin))
		{
			return direction;
		}
		if (!WillEnterCarZone(position, direction, margin))
		{
			return direction;
		}

		const float angles[] = { 30.0f, 60.0f, 90.0f, 120.0f };
		for (float angle : angles)
		{
			for (int sign = 0; sign < 2; sign++)
			{
				const float s = (sign == 0) ? m_side : -m_side;
				const Vector3 candidate = Rotate(direction, angle * s);
				if (!WillEnterCarZone(position, candidate, margin))
				{
					m_side = s;
					m_detouring = true;
					m_holdAngle = angle * s;
					m_holdTimer = HOLD_TIME;
					return candidate;
				}
			}
		}
		return direction;
	}

	// CharacterController::Execute のあとに呼ぶ
	// before：動く前の位置 / after：動いたあとの位置 / moveSpeed：渡した速度 / isWalking：歩こうとしたか
	void Update(const Vector3& before, const Vector3& after, const Vector3& moveSpeed, bool isWalking, float deltaTime)
	{
		if (m_holdTimer > 0.0f)
		{
			m_holdTimer -= deltaTime;
		}

		if (m_detouring)
		{
			m_detourTime += deltaTime;
		}
		else
		{
			m_detourTime = 0.0f;
		}

		if (m_avoidTimer > 0.0f)
		{
			m_avoidTimer -= deltaTime;
		}
		if (m_repeatTimer > 0.0f)
		{
			m_repeatTimer -= deltaTime;
			if (m_repeatTimer <= 0.0f)
			{
				m_repeatCount = 0;
			}
		}

		if (!isWalking)
		{
			m_blockedTimer = 0.0f;
			return;
		}

		const float expected = std::sqrt(moveSpeed.x * moveSpeed.x + moveSpeed.z * moveSpeed.z) * deltaTime;
		const float dx = after.x - before.x;
		const float dz = after.z - before.z;
		const float moved = std::sqrt(dx * dx + dz * dz);

		if (expected > 0.001f && moved < expected * MOVE_RATE_LIMIT)
		{
			m_blockedTimer += deltaTime;
		}
		else
		{
			m_blockedTimer -= deltaTime * 2.0f;
			if (m_blockedTimer < 0.0f)
			{
				m_blockedTimer = 0.0f;
			}
		}

		if (m_blockedTimer >= BLOCK_TIME)
		{
			// ずれて歩いている途中でも止まったら、反対側へ変える
			if (m_avoidTimer > 0.0f)
			{
				m_side = -m_side;
			}

			// 続けて詰まるときは、横へ歩く時間を少しずつ長くする
			m_avoidTimer = AVOID_TIME + AVOID_TIME_ADD * static_cast<float>(m_repeatCount);
			if (m_repeatCount < 3)
			{
				m_repeatCount++;
			}
			m_repeatTimer = 2.0f;
			m_blockedTimer = 0.0f;
		}
	}

	// 障害物にぶつかっている、またはよけている最中か（ジャンプ攻撃を始めない判断に使う）
	bool IsBlocked() const
	{
		return m_blockedTimer > 0.0f || m_avoidTimer > 0.0f || m_detouring;
	}

	// 敵からプレイヤーまで、間に障害物がないか（体の幅の3本で調べる。プレイヤー自身の体は無視する）
	static bool HasClearPath(const Vector3& from, const Vector3& to, float radius)
	{
		Vector3 dir = to - from;
		dir.y = 0.0f;
		const float dist = dir.Length();
		if (dist < 1.0f)
		{
			return true;
		}
		dir.Normalize();
		return FreeDistance(from, dir, radius, dist) >= dist - radius - 90.0f;
	}

	// 回り込みを続けている時間（秒）。長いときは、回り込みをあきらめて攻撃するために使う
	float DetourTime() const
	{
		return m_detourTime;
	}

	// その場所に立てるか（周りの8方向に、体の半径+余裕の中に障害物がないか）
	static bool IsSpotClear(const Vector3& position, float radius)
	{
		for (int i = 0; i < 8; i++)
		{
			const float rad = i * 3.14159265f / 4.0f;
			Vector3 start = position;
			start.y = position.y + RAY_HEIGHT;
			Vector3 end = start + Vector3(std::cos(rad), 0.0f, std::sin(rad)) * (radius + 30.0f);

			Vector3 hitPos;
			if (PhysicsWorld::GetInstance()->RayTest(start, end, hitPos))
			{
				return false;
			}
		}
		return true;
	}

	void Reset()
	{
		m_detourTime = 0.0f;
		m_holdTimer = 0.0f;
		m_detouring = false;
		m_blockedTimer = 0.0f;
		m_avoidTimer = 0.0f;
		m_repeatCount = 0;
		m_repeatTimer = 0.0f;
	}

private:
	// 車やドラム缶の範囲（X最小, X最大, Z最小, Z最大）。ステージの車の大きさから求めた値
	static bool IsInCarZone(const Vector3& p, float margin, int zoneCount = 1000)
	{
		static const float cars[][4] = {
			{ 1685.0f, 2215.0f, -300.0f, -102.0f },
			{ 2540.0f, 3000.0f, -340.0f, -160.0f },
			{ 4920.0f, 5380.0f,  170.0f,  350.0f },
			{ 7750.0f, 8250.0f,  185.0f,  380.0f },
			{ 9140.0f, 9640.0f, -295.0f, -100.0f },
			{ 10715.0f, 11245.0f, 172.0f, 370.0f },
			// ドラム缶
			{ 1100.0f, 1160.0f, 560.0f, 620.0f },
			{ 2090.0f, 2150.0f, 540.0f, 600.0f },
			{ 2780.0f, 2840.0f, -600.0f, -540.0f },
			{ 2950.0f, 3010.0f, -560.0f, -500.0f },
			{ 3050.0f, 3110.0f, 560.0f, 620.0f },
			{ 3600.0f, 3660.0f, 530.0f, 590.0f },
			{ 9600.0f, 9660.0f, -560.0f, -500.0f },
			{ 9590.0f, 9650.0f, 470.0f, 530.0f },
			{ 10450.0f, 10510.0f, -610.0f, -550.0f },
			{ 10750.0f, 10810.0f, 560.0f, 620.0f },
			{ 11760.0f, 11820.0f, -560.0f, -500.0f },
			{ 11360.0f, 11420.0f, -520.0f, -460.0f },
			{ 11480.0f, 11540.0f, 470.0f, 530.0f },
			{ 11600.0f, 11660.0f, -570.0f, -510.0f },
		};
		const int total = static_cast<int>(sizeof(cars) / sizeof(cars[0]));
		const int count = (zoneCount < total) ? zoneCount : total;
		for (int i = 0; i < count; i++)
		{
			const float* c = cars[i];
			if (p.x > c[0] - margin && p.x < c[1] + margin &&
				p.z > c[2] - margin && p.z < c[3] + margin)
			{
				return true;
			}
		}
		return false;
	}

	static bool WillEnterCarZone(const Vector3& position, const Vector3& direction, float margin)
	{
		for (float d = 100.0f; d <= 400.0f; d += 100.0f)
		{
			if (IsInCarZone(position + direction * d, margin))
			{
				return true;
			}
		}
		return false;
	}

	// 向きを、度（右が＋）だけ回す
	static Vector3 Rotate(const Vector3& direction, float degree)
	{
		const float rad = degree * 3.14159265f / 180.0f;
		const float c = std::cos(rad);
		const float s = std::sin(rad);
		return Vector3(direction.x * c + direction.z * s, 0.0f, -direction.x * s + direction.z * c);
	}

	// 進む先で、障害物にぶつかるまでの距離（体の幅いっぱいの3本で調べる。ふさがっていなければ look）
	static float FreeDistance(const Vector3& position, const Vector3& direction, float radius, float look)
	{
		const Vector3 sideDir(direction.z, 0.0f, -direction.x);
		const float offsets[] = { 0.0f, radius, -radius };
		float nearest = look;

		for (float offset : offsets)
		{
			Vector3 start = position + direction * (radius + 10.0f) + sideDir * offset;
			start.y = position.y + RAY_HEIGHT;
			Vector3 end = start + direction * look;

			Vector3 hitPos;
			if (PhysicsWorld::GetInstance()->RayTest(start, end, hitPos))
			{
				const float dx = hitPos.x - start.x;
				const float dz = hitPos.z - start.z;
				const float d = std::sqrt(dx * dx + dz * dz);
				if (d < nearest)
				{
					nearest = d;
				}
			}
		}
		return nearest;
	}

	static constexpr int   CAR_ZONE_COUNT = 6;       // 範囲の表の、はじめの何個が車か（残りはドラム缶）
	static constexpr float HOLD_TIME = 1.6f;         // よけた向きを保つ時間（秒）
	static constexpr float CAR_MARGIN = 60.0f;       // 車の周りに空ける余裕
	static constexpr float LOOK_DISTANCE = 400.0f;   // 先読みする距離
	static constexpr float RAY_HEIGHT = 50.0f;       // 調べる高さ（足元から）。これより低い段差は、よけない
	static constexpr float BLOCK_TIME = 0.3f;        // この時間、進めなかったら詰まりとみなす（秒）
	static constexpr float AVOID_TIME = 0.9f;        // 詰まったとき、横へ歩く時間（秒）
	static constexpr float AVOID_TIME_ADD = 0.6f;    // 続けて詰まるたびに足す時間（秒）
	static constexpr float MOVE_RATE_LIMIT = 0.4f;   // 進むはずの距離のこの割合より少ないと「進めていない」
	static constexpr float FORWARD_RATE = 0.2f;      // 横へ歩いている間、前へ進む割合

	float m_blockedTimer = 0.0f;
	float m_avoidTimer = 0.0f;
	int   m_repeatCount = 0;
	float m_repeatTimer = 0.0f;
	float m_holdTimer = 0.0f;                        // よけた向きを保つ残り時間
	float m_holdAngle = 0.0f;                        // 保つ向き（度）
	float m_detourTime = 0.0f;
	bool  m_detouring = false;                       // 前がふさがっていて、よけた向きに歩いている
	float m_side = 1.0f;                             // ずれる向き（1：右、-1：左）
};