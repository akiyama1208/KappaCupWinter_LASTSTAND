#pragma once

// アウトゲーム（タイトル・クリア・ゲームオーバー・リザルト）の動きの部品

// 画面に漂う粒（紙吹雪・火の粉・ほこり）
enum EnParticleType
{
    enParticle_Confetti,   // 紙吹雪（上から落ちる。クリア画面）
    enParticle_Ember,      // 火の粉（下から昇る。ゲームオーバー画面）
    enParticle_Dust,       // ほこり（ゆっくり流れる。タイトル・遊び方・リザルト）
};

class ScreenParticles : public IGameObject
{
public:
    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;

    // 粒の種類（NewGOのすぐあとに呼ぶ）
    void SetType(EnParticleType type)
    {
        m_type = type;
    }

private:
    static const int COUNT = 30;

    struct Particle
    {
        Vector3 position;
        Vector3 velocity;
        float   sizeX = 1.0f;
        float   sizeY = 1.0f;
        float   rotation = 0.0f;
        float   rotationSpeed = 0.0f;
        float   phase = 0.0f;
        Vector4 color;
    };

    void ResetParticle(Particle& particle, bool isFirst);

    EnParticleType m_type = enParticle_Dust;
    SpriteRender   m_sprites[COUNT];
    Particle       m_particles[COUNT];
    float          m_timer = 0.0f;
};

// 黒い画面から、だんだん見えてくる（画面が変わったときに使う）
class ScreenFade : public IGameObject
{
public:
    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;

    // fadeTime：見えてくるまでの時間（秒）
    // holdTime：見えてくる前に、真っ暗なまま待つ時間（秒）。NewGOのすぐあとに呼ぶ
    void Init(float fadeTime, float holdTime = 0.0f)
    {
        m_fadeTime = fadeTime;
        m_holdTime = holdTime;
    }

private:
    SpriteRender m_sprite;
    float m_fadeTime = 0.8f;
    float m_holdTime = 0.0f;
    float m_timer = 0.0f;
};