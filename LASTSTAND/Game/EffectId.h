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
    constexpr int BOSS_DEATH = 14;          // ボスが倒れるときの演出
    constexpr int MAX_ID = 16;

    // エフェクトの大きさの基準（Effekseerの単位は小さいので大きくする）
    // 見た目を変えたいときは、ここの数字だけを変える
    constexpr float SCALE_HIT_SPARK = 30.0f;
    constexpr float SCALE_MUZZLE_FLASH = 15.0f;
    constexpr float SCALE_ENEMY_EXPLOSION = 40.0f;
    constexpr float SCALE_HEAL = 30.0f;
    constexpr float SCALE_BOSS_DEATH = 30.0f;

    // 敵の弾が狙う、プレイヤーの足元からの高さ（命中の火花も同じ高さに出す）
    const float PLAYER_AIM_HEIGHT = 80.0f;

    // 敵の爆発：足元からの高さと、消える何秒前に出すか
    const float EXPLOSION_HEIGHT = 20.0f;
    const float EXPLOSION_LEAD_TIME = 0.1f;
    // 敵1は、倒れた体の位置が足元の位置とずれる。プレイヤー側にずらす距離（マイナスなら逆）
    const float ENEMY1_EXPLOSION_SHIFT = 100.0f;

    // ボスの死亡演出：ボスが消える何秒前に始めるか、何秒で止めるか
    // boss_death.efk は、最後に画面が白くなる。その白い部分がボスの消える瞬間に重なるようにする
    const float BOSS_DEATH_START_BEFORE_END = 4.5f;
    const float BOSS_DEATH_PLAY_TIME = 6.3f;
    const float BOSS_DEATH_HEIGHT = 100.0f;
    // 画面全体を白くする：ボスが消える何秒前に始めるか、白くなるまでの時間、全体の長さ
    // 全体の長さは、ボスが消えてからクリア画面が出るまで（Game.cpp の CLEAR_DELAY）に合わせる
    const float BOSS_FLASH_START_BEFORE_END = 0.5f;
    const float BOSS_FLASH_FADE_IN = 0.8f;
    const float BOSS_FLASH_TOTAL_TIME = 2.45f;
    const float BOSS_FLASH_MAX_ALPHA = 0.5f;    // 画面を白くする強さ（1.0 で真っ白）
    // ボスの体に固定した、エフェクトの位置（ボスから見て。ボスの向きで回る）
    const float BOSS_DEATH_SHIFT = 200.0f;        // 前（ボスが向いている方）へ。マイナスなら後ろ
    const float BOSS_DEATH_SHIFT_SIDE = 0.0f;     // ボスの左へ。マイナスなら右
}

inline float DefaultEffectScale(int id)
{
    switch (id)
    {
    case EffectId::HIT_SPARK:       return EffectId::SCALE_HIT_SPARK;
    case EffectId::MUZZLE_FLASH:    return EffectId::SCALE_MUZZLE_FLASH;
    case EffectId::ENEMY_EXPLOSION: return EffectId::SCALE_ENEMY_EXPLOSION;
    case EffectId::HEAL:            return EffectId::SCALE_HEAL;
    case EffectId::BOSS_DEATH:      return EffectId::SCALE_BOSS_DEATH;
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
    RegisterEffectIfExists(EffectId::BOSS_DEATH, "Assets/effect/boss_death.efk", u"Assets/effect/boss_death.efk");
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
inline EffectEmitter* PlayEffect(int id, const Vector3& position, float scale = 1.0f, const char* name = nullptr)
{
    if (id < 0 || id >= EffectId::MAX_ID || !EffectRegistered()[id])
    {
        return nullptr;
    }

    EffectEmitter* emitter = NewGO<EffectEmitter>(0, name);
    emitter->Init(id);
    emitter->SetPosition(position);
    const float s = DefaultEffectScale(id) * scale;
    emitter->SetScale(Vector3(s, s, s));
    emitter->Play();
    return emitter;
}

// エフェクトが登録されているか
inline bool IsEffectRegistered(int id)
{
    return id >= 0 && id < EffectId::MAX_ID && EffectRegistered()[id];
}

// 指定した時間がたったら、エフェクトを止める部品
// （ずっと出続けるエフェクトを、決まった時間で終わらせるために使う）
class EffectStopper : public IGameObject
{
public:
    bool Start() override
    {
        return true;
    }

    void Init(const char* effectName, float playTime)
    {
        m_effectName = effectName;
        m_playTime = playTime;
    }

    void Update() override
    {
        m_timer += 1.0f / 60.0f;
        if (m_timer < m_playTime)
        {
            return;
        }

        // 名前で探して、まだ残っているときだけ止める
        EffectEmitter* emitter = FindGO<EffectEmitter>(m_effectName);
        if (emitter != nullptr)
        {
            emitter->Stop();
        }
        DeleteGO(this);
    }

private:
    const char* m_effectName = nullptr;
    float m_playTime = 0.0f;
    float m_timer = 0.0f;
};

// エフェクトを再生して、playTime 秒後に止める
inline bool PlayEffectForTime(int id, const Vector3& position, float playTime, float scale = 1.0f)
{
    static const char* EFFECT_NAME = "timedEffect";

    if (PlayEffect(id, position, scale, EFFECT_NAME) == nullptr)
    {
        return false;
    }
    EffectStopper* stopper = NewGO<EffectStopper>(0);
    stopper->Init(EFFECT_NAME, playTime);
    return true;
}

// 画面全体を白くする部品（だんだん白くなり、時間が来たら消える）
class ScreenFlash : public IGameObject
{
public:
    bool Start() override
    {
        m_sprite.Init("Assets/sprite/white.dds", 2000.0f, 1200.0f);
        m_sprite.SetPosition(Vector3(0.0f, 0.0f, 0.0f));
        m_sprite.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, 0.0f));
        m_sprite.Update();
        return true;
    }

    void Init(float fadeInTime, float totalTime, float maxAlpha)
    {
        m_fadeInTime = fadeInTime;
        m_totalTime = totalTime;
        m_maxAlpha = maxAlpha;
    }

    void Update() override
    {
        m_timer += 1.0f / 60.0f;

        float alpha = m_timer / m_fadeInTime;
        if (alpha > 1.0f)
        {
            alpha = 1.0f;
        }
        alpha *= m_maxAlpha;
        m_sprite.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
        m_sprite.Update();

        if (m_timer >= m_totalTime)
        {
            DeleteGO(this);
        }
    }

    void Render(RenderContext& rc) override
    {
        m_sprite.Draw(rc);
    }

private:
    SpriteRender m_sprite;
    float m_fadeInTime = 1.0f;
    float m_totalTime = 2.0f;
    float m_maxAlpha = 1.0f;
    float m_timer = 0.0f;
};