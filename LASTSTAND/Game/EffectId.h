#pragma once
#include <stdio.h>

// エフェクトの番号とファイル（Assets/effect/ に .efk を置く）
// ファイルがないエフェクトは、読み込まず、再生もしない（ゲームは止まらない）
namespace EffectId
{
    constexpr int HIT_SPARK = 10;           // 弾が当たった火花
    constexpr int MUZZLE_FLASH = 11;        // 銃口の光
    constexpr int ENEMY_EXPLOSION = 12;     // 敵が倒れたときの爆発
    constexpr int HEAL = 13;                // 回復アイテムを取った光
    constexpr int MAX_ID = 16;

    // エフェクトの大きさの基準（Effekseerの単位は小さいので大きくする）
    // 見た目を変えたいときは、ここの数字だけを変える
    constexpr float SCALE_HIT_SPARK = 30.0f;
    constexpr float SCALE_MUZZLE_FLASH = 15.0f;
    constexpr float SCALE_ENEMY_EXPLOSION = 40.0f;
    constexpr float SCALE_HEAL = 30.0f;

    // 敵の爆発：足元からの高さと、消える何秒前に出すか
    const float EXPLOSION_HEIGHT = 20.0f;
    const float EXPLOSION_LEAD_TIME = 0.1f;
}

inline float DefaultEffectScale(int id)
{
    switch (id)
    {
    case EffectId::HIT_SPARK:       return EffectId::SCALE_HIT_SPARK;
    case EffectId::MUZZLE_FLASH:    return EffectId::SCALE_MUZZLE_FLASH;
    case EffectId::ENEMY_EXPLOSION: return EffectId::SCALE_ENEMY_EXPLOSION;
    case EffectId::HEAL:            return EffectId::SCALE_HEAL;
    default:                        return 1.0f;
    }
}

// 登録できたエフェクトの記録
inline bool* EffectRegistered()
{
    static bool registered[EffectId::MAX_ID] = {};
    return registered;
}

// ファイルがあれば登録する
inline void RegisterEffectIfExists(int id, const char* checkPath, const char16_t* path)
{
    FILE* fp = nullptr;
    fopen_s(&fp, checkPath, "rb");
    if (fp == nullptr)
    {
        return;
    }
    fclose(fp);

    EffectEngine::GetInstance()->ResistEffect(id, path);
    EffectRegistered()[id] = true;
}

// エフェクトを読み込む（Game の初期化で1回呼ぶ）
inline void RegisterEffects()
{
    // Effekseer のメッセージ（読み込みの失敗など）を、VS の「出力」ウィンドウに出す
    Effekseer::SetLogger([](Effekseer::LogType type, const std::string& message)
        {
            std::string text = "[Effekseer] " + message + "\n";
            OutputDebugStringA(text.c_str());
        });

    RegisterEffectIfExists(EffectId::HIT_SPARK, "Assets/effect/hit_spark.efk", u"Assets/effect/hit_spark.efk");
    RegisterEffectIfExists(EffectId::MUZZLE_FLASH, "Assets/effect/muzzle_flash.efk", u"Assets/effect/muzzle_flash.efk");
    RegisterEffectIfExists(EffectId::ENEMY_EXPLOSION, "Assets/effect/enemy_explosion.efk", u"Assets/effect/enemy_explosion.efk");
    RegisterEffectIfExists(EffectId::HEAL, "Assets/effect/heal.efk", u"Assets/effect/heal.efk");
}

// エフェクトの読み込みを、ゲーム開始の数フレーム後に行う（Game の Update で毎フレーム呼ぶ）
// エンジンは、画像を読み込む部品を、最初のフレームの開始時に設定する。
// それより前に読み込むと、ライブラリが落ちるため、少し待ってから読み込む。
inline void UpdateEffectRegistration()
{
    static bool done = false;
    static int frameCount = 0;
    if (done)
    {
        return;
    }
    frameCount++;
    if (frameCount < 3)
    {
        return;
    }
    RegisterEffects();
    done = true;
}

// エフェクトを再生する（再生が終わると自動で消える）
// 戻り値は再生中のエフェクト（再生できなかったときは nullptr）
// scale は、基準の大きさに掛ける倍率（1.0 でそのまま）
inline EffectEmitter* PlayEffect(int id, const Vector3& position, float scale = 1.0f)
{
    if (id < 0 || id >= EffectId::MAX_ID || !EffectRegistered()[id])
    {
        return nullptr;
    }

    EffectEmitter* emitter = NewGO<EffectEmitter>(0);
    emitter->Init(id);
    emitter->SetPosition(position);
    const float s = DefaultEffectScale(id) * scale;
    emitter->SetScale(Vector3(s, s, s));
    emitter->Play();
    return emitter;
}