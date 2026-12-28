#pragma once

namespace World {
constexpr int Width = 1280;
constexpr int Height = 720;
constexpr int Ground = 590;
constexpr int BirdSize = 60;
constexpr int PipeWidth = 62;
constexpr int Gap = 170;
constexpr int Spacing = 260;
constexpr int MaxHeightChange = 80;
// 同比例减小升力和重力，降低单击高度而不加快按键节奏。
constexpr double Lift = -5.25;
constexpr double Gravity = 0.30;
constexpr double Speed = 2.5;  // 每个 60 Hz 基准帧移动的逻辑像素
struct Difficulty {
    int gap, spacing, maxChange;
    double speed;
};
constexpr Difficulty Levels[] = {
    {Gap, Spacing, MaxHeightChange, Speed},
    {150, 235, 95, 3.0},
    {135, 210, 110, 3.5}
};
constexpr int SunsetScore = 10;
constexpr int NightScore = 20;
constexpr int CrownScore = 30;
constexpr int RainbowScore = 40;
constexpr int VisitorOdds = 3; // 每局独立抽取一次，概率为 1/3
constexpr int DeathMs = 500;
constexpr int Tile = 64;
}
