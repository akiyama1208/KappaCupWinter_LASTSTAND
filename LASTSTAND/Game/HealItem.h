#pragma once

class Player;

// 敵が落とす回復アイテム
class HealItem : public IGameObject
{
public:
	// 確率で回復アイテムを出す（敵が倒れたときに呼ぶ）
	static void TrySpawn(const Vector3& position, int percent);

	bool Start() override;
	void Update() override;
	void Render(RenderContext& rc) override;

	void SetPosition(const Vector3& position)
	{
		m_position = position;
	}

private:
	ModelRender m_modelRender;
	Vector3 m_position;
	Player* m_player = nullptr;
	float m_time = 0.0f;			// 出てからの経過時間
};