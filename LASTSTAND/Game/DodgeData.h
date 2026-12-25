#pragma once

// 回避の移動距離のデータ（player_dodge_*.tka のアニメーションに合わせた値）
// FBX の動きから、1フレーム（1/30秒）ごとの「回避を始めてから進んだ距離」を取り出したもの
// アニメーションの根元の動きは取り除いてあるので、プレイヤーの移動はこの表で行う
namespace DodgeData
{
    // 回避の種類（Player.cpp の enPlayerClip_Num からの番号と同じ）
    enum EnDodge
    {
        enDodge_Forward,    // 前転（立ち止まり・歩き）
        enDodge_Run,        // 前転（ダッシュ中）
        enDodge_Left,       // 左へ回避
        enDodge_Right,      // 右へ回避
        enDodge_Num
    };

    constexpr float DIST_FORWARD[] = {
        0.0f, 2.0f, 4.3f, 7.5f, 12.6f, 20.4f, 30.9f, 44.3f,
        59.8f, 77.0f, 95.7f, 116.2f, 137.5f, 158.7f, 178.0f, 194.9f,
        208.6f, 217.4f, 224.8f, 231.8f, 238.6f, 245.8f, 253.2f, 260.3f,
        266.6f, 271.6f, 276.3f, 280.8f, 284.7f, 288.2f, 291.2f, 293.4f,
        295.1f, 296.4f, 297.2f, 297.7f,
    };

    constexpr float DIST_RUN[] = {
        0.0f, 13.7f, 27.4f, 45.1f, 65.9f, 87.5f, 110.8f, 135.0f,
        160.0f, 185.0f, 209.8f, 234.6f, 259.4f, 283.1f, 299.5f, 308.5f,
        313.1f, 319.1f, 328.5f, 338.3f, 346.5f, 352.2f, 357.9f, 363.8f,
        369.4f, 374.7f, 379.2f, 383.1f, 386.5f, 389.6f, 392.2f, 394.2f,
        395.5f,
    };

    constexpr float DIST_LEFT[] = {
        0.0f, 1.2f, 2.5f, 4.5f, 8.0f, 14.8f, 25.1f, 38.4f,
        53.9f, 71.2f, 89.9f, 109.0f, 128.2f, 147.6f, 167.1f, 185.7f,
        200.3f, 210.9f, 220.1f, 229.5f, 238.8f, 246.4f, 253.6f, 260.4f,
        266.1f, 271.0f, 275.4f, 279.3f, 282.3f, 284.8f, 287.2f, 289.3f,
        290.9f, 291.9f, 292.6f,
    };

    constexpr float DIST_RIGHT[] = {
        -0.0f, 1.2f, 2.5f, 4.5f, 8.0f, 14.8f, 25.1f, 38.4f,
        53.9f, 71.2f, 89.9f, 109.0f, 128.2f, 147.6f, 167.1f, 185.7f,
        200.3f, 210.9f, 220.1f, 229.5f, 238.8f, 246.4f, 253.6f, 260.4f,
        266.1f, 271.0f, 275.4f, 279.3f, 282.3f, 284.8f, 287.2f, 289.3f,
        290.9f, 291.9f, 292.6f,
    };

    constexpr int FRAME_COUNT[enDodge_Num] =
    {
        36,
        33,
        35,
        35
    };

    // 無敵の時間（回避を始めてからの秒数）。回避の動きが終わるまで、攻撃をよける
    // 回避の長さは、前転1.17秒・ダッシュ前転1.07秒・左右1.13秒
    constexpr float INVINCIBLE_END[enDodge_Num] = { 1.17f, 1.07f, 1.13f, 1.13f };

    inline const float* GetTable(int type)
    {
        switch (type)
        {
        case enDodge_Run:   return DIST_RUN;
        case enDodge_Left:  return DIST_LEFT;
        case enDodge_Right: return DIST_RIGHT;
        default:            return DIST_FORWARD;
        }
    }

    // 回避の長さ（秒）
    inline float GetDuration(int type)
    {
        return (FRAME_COUNT[type] - 1) / 30.0f;
    }

    // 回避を始めてから time 秒後までに進んだ距離
    inline float GetDistance(int type, float time)
    {
        const float* table = GetTable(type);
        const int last = FRAME_COUNT[type] - 1;

        if (time <= 0.0f)
        {
            return 0.0f;
        }
        const float position = time * 30.0f;
        if (position >= (float)last)
        {
            return table[last];
        }
        const int index = (int)position;
        const float rate = position - (float)index;
        return table[index] + (table[index + 1] - table[index]) * rate;
    }
}