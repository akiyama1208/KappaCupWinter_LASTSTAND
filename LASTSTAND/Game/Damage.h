#pragma once

// 敵の攻撃ダメージをここにまとめる（プレイヤーのHPは100）
namespace Damage
{
	// エネミー1：パンチ
	constexpr int ENEMY1_PUNCH = 15;
	// エネミー2（ドローン）：弾1発
	constexpr int ENEMY2_BULLET = 8;
	// エネミー3：ジャンプ攻撃の着地（倒れる）
	constexpr int ENEMY3_LAND = 30;
	// ボス：通常射撃（1発）
	constexpr int BOSS_NORMAL_SHOT = 12;
	// ボス：連射（1発。3発で15）
	constexpr int BOSS_BARRAGE_BULLET = 5;
	// ボス：近距離攻撃
	constexpr int BOSS_MELEE = 20;
	// ボス：範囲攻撃（ジャンプの着地。倒れる）
	constexpr int BOSS_SLAM = 40;

	// ボスのHPが半分以下になったときの強化
	constexpr float BOSS_ENRAGE_DAMAGE_RATE = 1.3f;		// ダメージの倍率
	constexpr float BOSS_ENRAGE_INTERVAL_RATE = 0.75f;	// 攻撃間隔の倍率（小さいほど速い）

	// 敵が倒れたときに回復アイテムを落とす確率（%）エネミー1・2（あとで調整）
	constexpr int HEAL_DROP_PERCENT = 50;
	// エネミー3は必ず落とす
	constexpr int HEAL_DROP_PERCENT_ENEMY3 = 100;
	// 回復アイテムで回復するHP
	constexpr int HEAL_AMOUNT = 25;
}