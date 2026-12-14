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

	// 敵が倒れたときに回復アイテムを落とす確率（%）
	constexpr int HEAL_DROP_PERCENT = 80;
	// 回復アイテムで回復するHP
	constexpr int HEAL_AMOUNT = 25;
}
