#pragma once
#include "SoundId.h"

// タイトル、クリア、ゲームオーバー、結果画面のBGMと、メニュー・回復・爆発の効果音
// 音が大きい・小さい場合は、VOLUME の数字だけ直せばよい
namespace SceneSound
{
    enum EnSound
    {
        enSound_TitleBgm,
        enSound_ClearBgm,
        enSound_OverBgm,
        enSound_ResultBgm,
        enSound_Decide,     // 決定音
        enSound_Select,     // 選択音（メニューを上下に動かすとき）
        enSound_Heal,       // 回復
        enSound_EnemyExplosion, // 敵の爆発
        enSound_BossExplosion,  // ボスの爆発
        enSound_GameBgm,        // ゲーム中のBGM
        enSound_BossBgm,        // ボス戦のBGM
        enSound_Num
    };

    struct SoundInfo
    {
        int         bank;     // ResistWaveFileBank の番号（他の音と重ならない値）
        const char* path;
        float       volume;
    };

    inline const SoundInfo& GetInfo(int id)
    {
        static const SoundInfo table[enSound_Num] =
        {
            { 70, "Assets/sound/titlebgm.wav",         0.35f },
            { 71, "Assets/sound/clearbgm.wav",         0.55f },
            { 72, "Assets/sound/overbgm.wav",          0.8f },
            { 73, "Assets/sound/resultbgm.wav",        0.55f },
            { 74, "Assets/sound/decide.wav",           2.0f },
            { 75, "Assets/sound/select.wav",           1.5f },
            { 76, "Assets/sound/heal.wav",             2.5f },
            { 77, "Assets/sound/explosion_enemy.wav",  2.5f },
            { 78, "Assets/sound/explosion_boss.wav",   1.5f },
            { 79, "Assets/sound/gamebgm.wav",          0.4f },
            { 80, "Assets/sound/bossbgm.wav",          0.35f },
        };
        return table[id];
    }

    // 初めて使うときに、ファイルを読み込む
    inline void Register(int id)
    {
        static bool isRegistered[enSound_Num] = {};
        if (!isRegistered[id])
        {
            g_soundEngine->ResistWaveFileBank(GetInfo(id).bank, GetInfo(id).path);
            isRegistered[id] = true;
        }
    }

    // 画面が切り替わってから、真っ暗なまま待つ時間（秒）。BGMもこの時間だけ待ってから流れる
    // 長くすると、画面とBGMの始まりが遅くなる
    constexpr float TITLE_HOLD = 0.8f;
    constexpr float CLEAR_HOLD = 1.0f;
    constexpr float OVER_HOLD = 1.0f;
    constexpr float RESULT_HOLD = 0.8f;

    // 鳴っているBGM（画面が変わっても続けられるように、ここで持つ）
    inline SoundSource*& BgmSource()
    {
        static SoundSource* source = nullptr;
        return source;
    }

    inline int& BgmId()
    {
        static int id = -1;
        return id;
    }

    // 少し待ってからBGMを鳴らす部品
    class BgmStarter : public IGameObject
    {
    public:
        void Init(int id, float delay)
        {
            m_id = id;
            m_delay = delay;
        }

        void Update() override
        {
            m_timer += 1.0f / 60.0f;
            if (m_timer < m_delay)
            {
                return;
            }

            Register(m_id);
            SoundSource* source = NewGO<SoundSource>(0);
            source->Init(GetInfo(m_id).bank);
            source->SetVolume(GetInfo(m_id).volume);
            source->Play(true);
            BgmSource() = source;

            StarterPtr() = nullptr;
            DeleteGO(this);
        }

        static BgmStarter*& StarterPtr()
        {
            static BgmStarter* starter = nullptr;
            return starter;
        }

    private:
        int   m_id = -1;
        float m_delay = 0.0f;
        float m_timer = 0.0f;
    };

    inline void StopBgm()
    {
        if (BgmStarter::StarterPtr() != nullptr)
        {
            DeleteGO(BgmStarter::StarterPtr());
            BgmStarter::StarterPtr() = nullptr;
        }
        if (BgmSource() != nullptr)
        {
            DeleteGO(BgmSource());
            BgmSource() = nullptr;
        }
        BgmId() = -1;
    }

    // 指定のBGMが、鳴っている（または鳴る予定）か
    inline bool IsBgm(int id)
    {
        return BgmId() == id;
    }

    // BGMを流す。delay秒待ってから鳴らす
    // 同じBGMがすでに鳴っている（鳴る予定の）ときは、そのまま続ける（タイトル ⇔ 遊び方説明）
    inline void PlayBgm(int id, float delay = 0.0f)
    {
        if (BgmId() == id)
        {
            return;
        }

        StopBgm();
        BgmId() = id;

        if (delay <= 0.0f)
        {
            Register(id);
            SoundSource* source = NewGO<SoundSource>(0);
            source->Init(GetInfo(id).bank);
            source->SetVolume(GetInfo(id).volume);
            source->Play(true);
            BgmSource() = source;
            return;
        }

        BgmStarter* starter = NewGO<BgmStarter>(0);
        starter->Init(id, delay);
        BgmStarter::StarterPtr() = starter;
    }

    // 効果音を1回鳴らす
    inline void PlayEffect(int id)
    {
        Register(id);
        PlaySE(GetInfo(id).bank, GetInfo(id).volume);
    }
}