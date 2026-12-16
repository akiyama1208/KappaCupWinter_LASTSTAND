#pragma once
#include <cstdio>

// 画像のファイルが無いとき、Visual Studioの「出力」ウィンドウに、ファイルの名前を出す
inline void WarnIfMissing(const char* path)
{
    FILE* file = nullptr;
    if (fopen_s(&file, path, "rb") == 0 && file != nullptr)
    {
        fclose(file);
        return;
    }

    char message[256];
    sprintf_s(message, 256, "[HUD] 画像が見つかりません: %s\n", path);
    OutputDebugStringA(message);
}

// 画面の上の表示（HP、時間、スコア）の位置。ここを変えると、全部の位置が変わる
// 座標は、画面の中心が原点、右がプラス、上がプラス（1920x1080）
namespace HudLayout
{
    // 文字の画像の高さ
    constexpr float HP_LABEL_HEIGHT = 56.0f;

    // 左上：プレイヤーのHP
    constexpr float PLAYER_LABEL_X = -900.0f;   // 画像の左端
    constexpr float PLAYER_LABEL_Y = 505.0f;
    constexpr float PLAYER_BAR_X = -900.0f;     // バーの左端
    constexpr float PLAYER_BAR_Y = 455.0f;
    constexpr float PLAYER_BAR_WIDTH = 400.0f;
    constexpr float PLAYER_BAR_HEIGHT = 30.0f;

    // 上の真ん中：残り時間（「残り時間」の画像と、数字の画像。縦の中心）
    constexpr float TIME_Y = 470.0f;
    constexpr float TIME_LABEL_X = -180.0f;     // 「残り時間」の左端
    constexpr float TIME_DIGIT_X = 40.0f;       // 数字の左端
    constexpr float TIME_DIGIT_SCALE = 0.5f;    // 数字の大きさ（1.0で高さ96）

    // 右上：敵・ボスのHP（敵とボスは同時に出ないので、同じ場所）
    constexpr float ENEMY_LABEL_X = 500.0f;
    constexpr float ENEMY_LABEL_Y = 505.0f;
    constexpr float ENEMY_BAR_X = 500.0f;
    constexpr float ENEMY_BAR_Y = 455.0f;
    constexpr float ENEMY_BAR_WIDTH = 360.0f;
    constexpr float ENEMY_BAR_HEIGHT = 24.0f;

    // 右上の下：スコア
    constexpr float SCORE_PLATE_X = 700.0f;     // 板の中心
    constexpr float SCORE_PLATE_Y = 385.0f;
    constexpr float SCORE_PLATE_WIDTH = 440.0f;
    constexpr float SCORE_LABEL_OFFSET_X = 50.0f;    // 板の左端から、「スコア」の左端まで
    constexpr float SCORE_VALUE_OFFSET_X = 170.0f;   // 板の左端から、数字の左端まで
    constexpr float SCORE_LABEL_SCALE = 0.5f;

    // FontRenderの位置は文字の上。文字の中心は、指定した位置より、これだけ下（大きさ1のとき）
    constexpr float FONT_CENTER_DROP = 20.0f;

    // 右下：残弾
    constexpr float AMMO_PLATE_X = 640.0f;      // 板の中心
    constexpr float AMMO_PLATE_Y = -410.0f;
    constexpr float AMMO_PLATE_WIDTH = 560.0f;
    constexpr float AMMO_LABEL_OFFSET_X = 50.0f;     // 板の左端から、「残弾」の左端まで
    constexpr float AMMO_LABEL_SCALE = 0.8f;
    constexpr float AMMO_DIGIT_OFFSET_X = 160.0f;    // 板の左端から、数字の左端まで
    constexpr float AMMO_DIGIT_SCALE = 0.45f;
    constexpr float AMMO_ICON_OFFSET_X = -60.0f;     // 板の左端から、弾の絵の中心まで
    constexpr float AMMO_RELOAD_Y = -355.0f;         // 「リロード中」
}