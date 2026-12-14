#include "stdafx.h"
#include "BackGround.h"
#include "Player.h"

namespace
{
    // ================================================================
    // 進行と描く範囲の調整値（プレイヤーのX座標を基準にする）
    //   BACK_LIMIT  : 進んだ一番奥の位置から、これより後ろ(-X)へは戻れない
    //   DRAW_BEHIND : プレイヤーの後ろをどこまで描くか
    //   DRAW_AHEAD  : プレイヤーの前(+X)をどこまで描くか
    //   TRI_BUDGET  : 1フレームに描く三角形の上限（近い区間から順に描く）
    // ================================================================
    const float BACK_LIMIT = 600.0f;
    const float DRAW_BEHIND = 100000.0f;     
    const float DRAW_AHEAD = 100000.0f;    
    const int   TRI_BUDGET = 100000000;     

    // ステージを区間に分けたモデル。minX・maxX は区間内の部品がある範囲、tris は三角形の数。
    struct SectionInfo
    {
        const char* path;
        float minX;
        float maxX;
        int   tris;
    };
    const SectionInfo SECTIONS[] = {
        { "Assets/modelData/stage/LastStand_s00.tkm",    56.2f,  1007.7f,  46961 },
        { "Assets/modelData/stage/LastStand_s01.tkm",   817.7f,  1991.3f,  59623 },
        { "Assets/modelData/stage/LastStand_s02.tkm",  1550.0f,  2690.0f,  28051 },
        { "Assets/modelData/stage/LastStand_s03.tkm",  1992.6f,  3338.1f,  51310 },
        { "Assets/modelData/stage/LastStand_s04.tkm",  2799.5f,  3974.1f,  52334 },
        { "Assets/modelData/stage/LastStand_s05.tkm",  4070.0f,  4130.0f,   3994 },
        { "Assets/modelData/stage/LastStand_s06.tkm",  4413.9f,  5510.0f,  74096 },
        { "Assets/modelData/stage/LastStand_s07.tkm",  5306.3f,  6475.0f,  61097 },
        { "Assets/modelData/stage/LastStand_s08.tkm",  6170.9f,  7442.1f,  63068 },
        { "Assets/modelData/stage/LastStand_s09.tkm",  7065.6f,  8286.8f,  63068 },
        { "Assets/modelData/stage/LastStand_s10.tkm",  7750.0f,  8440.0f,  16040 },
        { "Assets/modelData/stage/LastStand_s11.tkm",  8721.0f, 10349.2f,  56164 },
        { "Assets/modelData/stage/LastStand_s12.tkm",  9369.7f, 10678.3f,  14292 },
        { "Assets/modelData/stage/LastStand_s13.tkm", 10200.0f, 11967.9f,  41412 },
        { "Assets/modelData/stage/LastStand_s14.tkm", 10466.1f, 12170.9f,  37316 },
        { "Assets/modelData/stage/LastStand_s15.tkm", 11800.0f, 12200.0f,   2078 },
        { "Assets/modelData/stage/LastStand_s16.tkm", 12780.0f, 13200.0f,  81078 },
        { "Assets/modelData/stage/LastStand_s17.tkm", 13200.0f, 14405.0f,  37808 },
        { "Assets/modelData/stage/LastStand_s18.tkm", 14000.0f, 15105.0f,  31692 },
        { "Assets/modelData/stage/LastStand_s19.tkm", 14800.0f, 16000.0f, 112684 }
    };
    const int SECTION_COUNT = static_cast<int>(sizeof(SECTIONS) / sizeof(SECTIONS[0]));
}

bool BackGround::Start()
{
    m_player = FindGO<Player>("player");

    // 地面。tkm は Y が上なので enModelUpAxisY を指定する。
    // レイトレの対象から外す（Init より前に呼ぶ）。ここが重さの原因だった。
    m_groundRender.SetRaytracingWorld(false);
    m_groundRender.Init(
        "Assets/modelData/stage/LastStand_ground.tkm",
        nullptr, 0, enModelUpAxisY);
    m_groundRender.Update();

    // 区間ごとのモデル
    for (int i = 0; i < SECTION_COUNT && i < MAX_SECTION; i++)
    {
        m_sections[i].SetRaytracingWorld(false);
        m_sections[i].Init(SECTIONS[i].path, nullptr, 0, enModelUpAxisY);
        m_sections[i].Update();
        m_sectionVisible[i] = false;
    }

    // 当たり判定は、見た目ではなく箱のモデルから作る。
    m_collisionModelRender.SetRaytracingWorld(false);
    m_collisionModelRender.Init(
        "Assets/modelData/stage/LastStand_col.tkm",
        nullptr, 0, enModelUpAxisY, false);
    m_collisionModelRender.Update();

    physicsStaticObject.CreateFromModel(
        m_collisionModelRender.GetModel(),
        m_collisionModelRender.GetModel().GetWorldMatrix()
    );

    return true;
}

void BackGround::Update()
{
    if (m_player == nullptr)
    {
        m_player = FindGO<Player>("player");
        if (m_player == nullptr)
        {
            return;
        }
    }

    const float playerX = m_player->position.x;

    // 進んだ一番奥の位置を覚えて、そこから BACK_LIMIT より後ろへは戻れなくする。
    if (playerX > m_maxProgressX)
    {
        m_maxProgressX = playerX;
    }
    m_player->SetLimitMinX(m_maxProgressX - BACK_LIMIT);

    // 範囲内の区間を集めて、プレイヤーに近い順に並べる。
    int   cand[MAX_SECTION];
    float dist[MAX_SECTION];
    int   candCount = 0;

    for (int i = 0; i < SECTION_COUNT && i < MAX_SECTION; i++)
    {
        m_sectionVisible[i] = false;

        if (playerX + DRAW_AHEAD < SECTIONS[i].minX ||
            playerX - DRAW_BEHIND > SECTIONS[i].maxX)
        {
            continue;
        }

        float d = 0.0f;   // プレイヤーがその区間の中にいれば 0
        if (playerX < SECTIONS[i].minX)      d = SECTIONS[i].minX - playerX;
        else if (playerX > SECTIONS[i].maxX) d = playerX - SECTIONS[i].maxX;

        cand[candCount] = i;
        dist[candCount] = d;
        candCount++;
    }

    // 距離の近い順（挿入ソート）
    for (int a = 1; a < candCount; a++)
    {
        int   ci = cand[a];
        float cd = dist[a];
        int   b = a - 1;
        while (b >= 0 && dist[b] > cd)
        {
            cand[b + 1] = cand[b];
            dist[b + 1] = dist[b];
            b--;
        }
        cand[b + 1] = ci;
        dist[b + 1] = cd;
    }

    // 近い区間から、三角形の予算に収まる分だけ描く。プレイヤーがいる区間は必ず描く。
    int used = 0;
    for (int a = 0; a < candCount; a++)
    {
        int i = cand[a];
        bool mustDraw = (dist[a] <= 0.0f);
        if (mustDraw || used + SECTIONS[i].tris <= TRI_BUDGET)
        {
            m_sectionVisible[i] = true;
            used += SECTIONS[i].tris;
        }
    }
}

void BackGround::Render(RenderContext& rc)
{
    m_groundRender.Draw(rc);

    for (int i = 0; i < SECTION_COUNT && i < MAX_SECTION; i++)
    {
        if (m_sectionVisible[i])
        {
            m_sections[i].Draw(rc);
        }
    }
}