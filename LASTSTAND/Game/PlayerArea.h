#pragma once

// プレイヤーが動ける範囲。最後のエリア（ボス）に入ると、そこから出られなくなる
namespace PlayerArea
{
    // 最後のエリアの入口。プレイヤーのXがこの値以上になると、ボスが出る（条件が揃っているとき）
    constexpr float BOSS_AREA_ENTER_X = 12500.0f;

    // ふだん動ける範囲（ステージに合わせて変える）
    constexpr float NORMAL_MIN_X = -300.0f;
    constexpr float NORMAL_MAX_X = 16000.0f;
    constexpr float NORMAL_MIN_Z = -1500.0f;
    constexpr float NORMAL_MAX_Z = 1500.0f;

    // 最後のエリアの範囲（入口の線から先、奥の壁まで）
    constexpr float BOSS_MIN_X = BOSS_AREA_ENTER_X;
    constexpr float BOSS_MAX_X = 16000.0f;
    constexpr float BOSS_MIN_Z = -1400.0f;
    constexpr float BOSS_MAX_Z = 1400.0f;

    // 最後のエリアに閉じ込めているか
    inline bool& IsLocked()
    {
        static bool locked = false;
        return locked;
    }

    // 敵ごとに決める、下がれる限界のX。これより後ろへは下がれない（最後のエリア以外のとき）
    inline float& RetreatLimitX()
    {
        static float limit = NORMAL_MIN_X;
        return limit;
    }

    // 下がれる限界を決める（いまより後ろへは戻さない）
    inline void SetRetreatLimit(float x)
    {
        if (x > RetreatLimitX())
        {
            RetreatLimitX() = x;
        }
    }

    inline void Lock() { IsLocked() = true; }

    // 閉じ込めと、下がれる限界を、元に戻す（ゲームの始めに呼ぶ）
    inline void Unlock()
    {
        IsLocked() = false;
        RetreatLimitX() = NORMAL_MIN_X;
    }

    // 範囲の外へ向かう速度だけを止める（中へ戻る動きは止めない）
    inline void LimitSpeed(const Vector3& position, Vector3& speed, float deltaTime)
    {
        const bool locked = IsLocked();
        const float minX = locked ? BOSS_MIN_X : RetreatLimitX();
        const float maxX = locked ? BOSS_MAX_X : NORMAL_MAX_X;
        const float minZ = locked ? BOSS_MIN_Z : NORMAL_MIN_Z;
        const float maxZ = locked ? BOSS_MAX_Z : NORMAL_MAX_Z;

        const float nextX = position.x + speed.x * deltaTime;
        const float nextZ = position.z + speed.z * deltaTime;

        if (nextX < minX && speed.x < 0.0f) speed.x = 0.0f;
        if (nextX > maxX && speed.x > 0.0f) speed.x = 0.0f;
        if (nextZ < minZ && speed.z < 0.0f) speed.z = 0.0f;
        if (nextZ > maxZ && speed.z > 0.0f) speed.z = 0.0f;
    }
}