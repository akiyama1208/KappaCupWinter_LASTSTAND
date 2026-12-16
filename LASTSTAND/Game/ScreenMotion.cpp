#include "stdafx.h"
#include "ScreenMotion.h"
#include <cmath>
#include <cstdlib>

namespace
{
    // 画面の広さ（1920x1080の中心が原点）
    constexpr float HALF_WIDTH = 1000.0f;
    constexpr float HALF_HEIGHT = 580.0f;

    float RandomRange(float minValue, float maxValue)
    {
        return minValue + (maxValue - minValue) * (static_cast<float>(rand()) / RAND_MAX);
    }
}

void ScreenParticles::ResetParticle(Particle& particle, bool isFirst)
{
    particle.phase = RandomRange(0.0f, 6.28f);
    particle.rotation = RandomRange(0.0f, 360.0f);

    switch (m_type)
    {
    case enParticle_Confetti:
    {
        // 紙吹雪：上から、ひらひら落ちる
        particle.position = Vector3(
            RandomRange(-HALF_WIDTH, HALF_WIDTH),
            isFirst ? RandomRange(-HALF_HEIGHT, HALF_HEIGHT) : HALF_HEIGHT,
            0.0f);
        particle.velocity = Vector3(0.0f, RandomRange(-260.0f, -140.0f), 0.0f);
        particle.sizeX = RandomRange(0.7f, 1.2f);
        particle.sizeY = particle.sizeX * 0.5f;
        particle.rotationSpeed = RandomRange(-180.0f, 180.0f);

        const Vector4 colors[] = {
            Vector4(1.0f, 0.85f, 0.2f, 1.0f),
            Vector4(0.3f, 0.75f, 1.0f, 1.0f),
            Vector4(1.0f, 1.0f, 1.0f, 1.0f),
            Vector4(1.0f, 0.4f, 0.3f, 1.0f),
        };
        particle.color = colors[rand() % 4];
        break;
    }
    case enParticle_Ember:
    {
        // 火の粉：下から、ゆらゆら昇る
        particle.position = Vector3(
            RandomRange(-HALF_WIDTH, HALF_WIDTH),
            isFirst ? RandomRange(-HALF_HEIGHT, HALF_HEIGHT) : -HALF_HEIGHT,
            0.0f);
        particle.velocity = Vector3(0.0f, RandomRange(80.0f, 220.0f), 0.0f);
        particle.sizeX = RandomRange(0.25f, 0.6f);
        particle.sizeY = particle.sizeX;
        particle.rotationSpeed = RandomRange(-90.0f, 90.0f);
        particle.color = Vector4(1.0f, RandomRange(0.35f, 0.65f), 0.1f, 0.85f);
        break;
    }
    default:
    {
        // ほこり：ゆっくり、横に流れる
        particle.position = Vector3(
            isFirst ? RandomRange(-HALF_WIDTH, HALF_WIDTH) : -HALF_WIDTH,
            RandomRange(-HALF_HEIGHT, HALF_HEIGHT),
            0.0f);
        particle.velocity = Vector3(RandomRange(20.0f, 70.0f), RandomRange(-10.0f, 20.0f), 0.0f);
        particle.sizeX = RandomRange(0.15f, 0.4f);
        particle.sizeY = particle.sizeX;
        particle.rotationSpeed = 0.0f;
        particle.color = Vector4(1.0f, 1.0f, 1.0f, RandomRange(0.15f, 0.35f));
        break;
    }
    }
}

bool ScreenParticles::Start()
{
    for (int i = 0; i < COUNT; i++)
    {
        m_sprites[i].Init("Assets/sprite/white.dds", 20.0f, 20.0f);
        ResetParticle(m_particles[i], true);
    }
    return true;
}

void ScreenParticles::Update()
{
    const float deltaTime = 1.0f / 60.0f;
    m_timer += deltaTime;

    for (int i = 0; i < COUNT; i++)
    {
        Particle& particle = m_particles[i];

        particle.position += particle.velocity * deltaTime;
        particle.rotation += particle.rotationSpeed * deltaTime;

        // 横にゆらゆら揺れる（ほこりは揺らさない）
        float sway = 0.0f;
        if (m_type != enParticle_Dust)
        {
            sway = sinf(m_timer * 2.0f + particle.phase) * 60.0f;
        }

        // 画面の外に出たら、反対側から出し直す
        const bool isOut =
            particle.position.y < -HALF_HEIGHT - 40.0f ||
            particle.position.y > HALF_HEIGHT + 40.0f ||
            particle.position.x > HALF_WIDTH + 40.0f;
        if (isOut)
        {
            ResetParticle(particle, false);
        }

        Quaternion rotation;
        rotation.SetRotationDegZ(particle.rotation);

        m_sprites[i].SetPosition(Vector3(particle.position.x + sway, particle.position.y, 0.0f));
        m_sprites[i].SetScale(Vector3(particle.sizeX, particle.sizeY, 1.0f));
        m_sprites[i].SetRotation(rotation);
        m_sprites[i].SetMulColor(particle.color);
        m_sprites[i].Update();
    }
}

void ScreenParticles::Render(RenderContext& rc)
{
    for (int i = 0; i < COUNT; i++)
    {
        m_sprites[i].Draw(rc);
    }
}

bool ScreenFade::Start()
{
    m_sprite.Init("Assets/sprite/white.dds", 2000.0f, 1200.0f);
    m_sprite.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 1.0f));
    m_sprite.Update();
    return true;
}

void ScreenFade::Update()
{
    m_timer += 1.0f / 60.0f;

    // 待ち時間のあいだは真っ暗なまま
    const float rate = (m_timer - m_holdTime) / m_fadeTime;
    if (rate >= 1.0f)
    {
        DeleteGO(this);
        return;
    }

    const float alpha = (rate <= 0.0f) ? 1.0f : 1.0f - rate;
    m_sprite.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, alpha));
    m_sprite.Update();
}

void ScreenFade::Render(RenderContext& rc)
{
    m_sprite.Draw(rc);
}