#include "raylib.h"
#include <vector>
#include <string>
#include <algorithm>
#include <cmath> 

const int W = 1200;
const int H = 720;

typedef enum GameScreen { MENU, SKIN, GAMEPLAY, END} GameScreen;

struct Triangle {
    Vector2 A,B,C;

    Triangle () {
        A = B = C = {0, 0};
    }

    Triangle (Vector2 _A, Vector2 _B, Vector2 _C) {
        A = _A;
        B = _B;
        C = _C;
    }
};

struct obstacles {
    float x, y1, y2;
    bool active = true;
    bool count = false;
    Triangle triUp;
    Triangle triDown;

    obstacles () {
        x = 1500;
        y1 = GetRandomValue(10000, 42000) / 100.0f;
        y2 = y1 + 200;
        active = true;
        count = false;
        triDown = Triangle({x + 118, y1}, {x, y1 - 429}, {x + 194, y1 - 429});
        triUp = Triangle({x + 118, y2}, {x, y2 + 429}, {x + 194, y2 + 429});
    }
};

Vector2 rotatePoint(Vector2 point, Vector2 center, float angleDeg) {
    float rad = angleDeg * DEG2RAD;
    float s = std::sin(rad);
    float c = std::cos(rad);
    
    float px = point.x - center.x;
    float py = point.y - center.y;
    
    float nx = px * c - py * s;
    float ny = px * s + py * c;
    
    return { nx + center.x, ny + center.y };
}

bool CheckCollisionPointRotatedRec(Vector2 point, Vector2 recCenter, float recW, float recH, float angleDeg) {
    Vector2 local = rotatePoint(point, recCenter, -angleDeg);
    
    Rectangle rec = {
        recCenter.x - recW * 0.5f,
        recCenter.y - recH * 0.5f,
        recW,
        recH
    };
    
    return CheckCollisionPointRec(local, rec);
}

void Extend(Texture2D tex, Vector2 pos) {
    if (CheckCollisionPointRec(GetMousePosition(), {pos.x - tex.width * 0.5f, pos.y - tex.height * 0.5f, (float)tex.width, (float)tex.height})) {
        DrawTextureEx(tex, {pos.x - tex.width * 0.5f * 1.2f, pos.y - tex.height * 0.5f * 1.2f}, 0, 1.2f, WHITE);
    }
    else {
        DrawTexture(tex, pos.x - tex.width * 0.5f, pos.y - tex.height * 0.5f, WHITE);
    }
}

int main() {
    InitWindow(W, H, "flappy plane");
    InitAudioDevice();
    SetTargetFPS(60);

    Font wowsers = LoadFont("assets/font/Wowsers/Wowsers_Italic.ttf");

    Texture2D texBackground = LoadTexture("assets/Backgrounds/background.png");
    Texture2D texGround = LoadTexture("assets/Backgrounds/groundSnow.png");
    Texture2D texLogoSkin = LoadTexture("assets/UI/skin.png");
    Texture2D texLogoFlappyPlane = LoadTexture("assets/UI/flappyplane.png");
    Texture2D texLogoGameOver = LoadTexture("assets/UI/textGameOver.png");
    Texture2D texLogoGetReady = LoadTexture("assets/UI/textGetReady.png");
    Texture2D texButtonExit = LoadTexture("assets/UI/buttonexit.png");
    Texture2D texButtonPlay = LoadTexture("assets/UI/buttonplay.png");
    Texture2D texButtonMenu = LoadTexture("assets/UI/buttonmenu.png");
    Texture2D texObsUp = LoadTexture("assets/Obstacles/rockSnow.png");
    Texture2D texObsDown = LoadTexture("assets/Obstacles/rockSnowDown.png");
    Texture2D texTap1 = LoadTexture("assets/UI/tap1.png");
    Texture2D texTap2 = LoadTexture("assets/UI/tap2.png");
    Texture2D texMedalGold = LoadTexture("assets/UI/medalGold.png");
    Texture2D texMedalSilver = LoadTexture("assets/UI/medalSilver.png");
    Texture2D texMedalBronze = LoadTexture("assets/UI/medalBronze.png");

    std::vector<Texture2D> texPlayer;
    for (int i = 1; i <= 4; i++) {
        texPlayer.push_back(LoadTexture(("assets/Planes/planeBlue" + std::to_string(i) + ".png").c_str()));
    }
    for (int i = 1; i <= 4; i++) {
        texPlayer.push_back(LoadTexture(("assets/Planes/planeGreen" + std::to_string(i) + ".png").c_str()));
    }
    for (int i = 1; i <= 4; i++) {
        texPlayer.push_back(LoadTexture(("assets/Planes/planeRed" + std::to_string(i) + ".png").c_str()));
    }
    for (int i = 1; i <= 4; i++) {
        texPlayer.push_back(LoadTexture(("assets/Planes/planeYellow" + std::to_string(i) + ".png").c_str()));
    }

    Vector2 player_pos = {300, H/2};
    Vector2 corners[4] = {
        { player_pos.x - texPlayer[0].width * 0.5f + 20, player_pos.y - texPlayer[0].height * 0.5f },  
        { player_pos.x + texPlayer[0].width * 0.5f - 10, player_pos.y - texPlayer[0].height * 0.5f },  
        { player_pos.x + texPlayer[0].width * 0.5f - 10, player_pos.y + texPlayer[0].height * 0.5f },  
        { player_pos.x - texPlayer[0].width * 0.5f + 20, player_pos.y + texPlayer[0].height * 0.5f }, 
    };
    float player_rotation = 0;
    float gravity = 500.0f;
    float jump_speed = 400.0f;
    float jump_time = 0.3f;
    bool hasjumped = false;

    std::vector<obstacles> obs;

    GameScreen CurrentScreen = MENU;
    float obs_speed = 500.0f;

    Music music_background = LoadMusicStream("assets/music/Funny Background Music For Games - Cartoon Background Music Instrumental.mp3");
    Music music_lose = LoadMusicStream("assets/music/Sad Violin - MLG Sound Effects (HD).mp3");

    PlayMusicStream(music_background);
    SetMusicVolume(music_background, 1.0f);
    SetMusicVolume(music_lose, 1.0f);

    Sound sou_hit = LoadSound("assets/music/Hit.wav");
    Sound sou_jump = LoadSound("assets/music/Jump.wav");

    float bgScroll = 0;
    float gScroll = 0;

    int skin_id = 0;
    int CurrentFrame = 0;
    int FramesCounter = 0;
    int FramesSpeed = 8;

    int CurrentFrameTap = 0;
    int FramesCounterTap = 0;

    bool shouldclose = false;
    bool hasStarted = false;
    bool GameOver = false;

    int score = 0;
    int high_score = 0;

    while (!WindowShouldClose() && !shouldclose) {
        float dt = GetFrameTime();
        FramesCounter++;
        FramesCounterTap++;

        UpdateMusicStream(music_background);
        UpdateMusicStream(music_lose);

        bgScroll -= dt * 100;
        if (bgScroll <= -texBackground.width) bgScroll += texBackground.width; 
        gScroll -= dt * 200;
        if (gScroll <= -texGround.width) gScroll += texGround.width;

        switch (CurrentScreen)
        {
            case MENU:
            {
                
            } break;
            case SKIN:
            {

            } break;
            case GAMEPLAY:
            {
                if (!hasStarted) {
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        hasStarted = true;
                        PlaySound(sou_jump);
                        hasjumped = true;
                        jump_time = 0.3f;
                        jump_speed = 400.0f;
                        gravity = 500.0f;
                    }
                }
                if (hasStarted) {
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        PlaySound(sou_jump);
                        hasjumped = true;
                        jump_time = 0.3f;
                        jump_speed = 400.0f;
                        gravity = 500.0f;
                    }

                    if (hasjumped) {
                        jump_time -= dt;
                        if (jump_time < -0.05) {
                            jump_time = 0;
                            hasjumped = false;
                        }
                    }

                    if (hasjumped) {
                        if (jump_time > 0) player_pos.y -= jump_speed * dt;
                        if (player_pos.y < 20) player_pos.y = 20;
                        if (player_rotation > 0) player_rotation -= 12;
                        if (player_rotation > -60) player_rotation -= 6;
                    }
                    else {
                        if (gravity + 20 <= 500) gravity += 10;
                        player_pos.y += gravity * dt;
                        if (player_pos.y > H - 20) {
                            PlaySound(sou_hit);
                            StopMusicStream(music_background);
                            PlayMusicStream(music_lose);
                            GameOver = true;
                            CurrentScreen = END;
                        }
                        if (player_rotation < 0) player_rotation += 8;
                        else if (player_rotation < 80) player_rotation += 6;
                    }

                    auto& tex = texPlayer[skin_id * 4 + CurrentFrame];
                    float hw = tex.width * 0.5f;
                    float hh = tex.height * 0.5f;

                    Vector2 raw[4] = {
                        { player_pos.x - hw + 20, player_pos.y - hh },
                        { player_pos.x + hw - 10, player_pos.y - hh },
                        { player_pos.x + hw - 10, player_pos.y + hh },
                        { player_pos.x - hw + 20, player_pos.y + hh },
                    };

                    for (int i = 0; i < 4; i++) {
                        corners[i] = rotatePoint(raw[i], player_pos, player_rotation);
                    }

                    for (auto &it:obs) {
                        it.x -= obs_speed * dt;
                        it.triDown.A.x -= obs_speed * dt;
                        it.triDown.B.x -= obs_speed * dt;
                        it.triDown.C.x -= obs_speed * dt;
                        it.triUp.A.x -= obs_speed * dt;
                        it.triUp.B.x -= obs_speed * dt;
                        it.triUp.C.x -= obs_speed * dt;
                        if (it.x <= player_pos.x && !it.count) {
                            score++;
                            high_score = std::max(high_score, score);
                            obs_speed += 1.0f;
                            it.count = true;
                        } 
                        for (auto &corner : corners) {
                            if (CheckCollisionPointTriangle(corner, it.triUp.A, it.triUp.B, it.triUp.C)) {
                                PlaySound(sou_hit);
                                GameOver = true;
                                CurrentScreen = END;
                                PlayMusicStream(music_lose);
                                StopMusicStream(music_background);
                            }
                            if (CheckCollisionPointTriangle(corner, it.triDown.A, it.triDown.B, it.triDown.C)) {
                                PlaySound(sou_hit);
                                GameOver = true;
                                CurrentScreen = END;
                                PlayMusicStream(music_lose);
                                StopMusicStream(music_background);
                            }
                        }
                        if (CheckCollisionPointRotatedRec(it.triUp.A, player_pos, hw, hh, player_rotation)) {
                            PlaySound(sou_hit);
                            GameOver = true;
                            CurrentScreen = END;
                            PlayMusicStream(music_lose);
                            StopMusicStream(music_background);
                        }
                        if (CheckCollisionPointRotatedRec(it.triDown.A, player_pos, hw, hh, player_rotation)) {
                            PlaySound(sou_hit);
                            GameOver = true;
                            CurrentScreen = END;
                            PlayMusicStream(music_lose);
                            StopMusicStream(music_background);
                        }
                        if (it.x < -300) it.active = false;
                    }


                    if (!obs.empty() && obs.back().x <= 900) {
                        obs.push_back(obstacles());
                    }

                    auto inactive = [](const auto& x) { return !x.active; };
                    obs.erase(std::remove_if(obs.begin(), obs.end(), inactive), obs.end());
                }
            } break;
            case END:
            {
                
            } break;
            default: break;
        }

        BeginDrawing();
            ClearBackground(RAYWHITE);

            for (int x = bgScroll; x < W + texBackground.width; x += texBackground.width) {
                DrawTexture(texBackground, x, 0, WHITE);
            }
            for (int x = gScroll; x < W + texGround.width; x += texGround.width) {
                DrawTexture(texGround, x, H - texGround.height, WHITE);
            }

            switch (CurrentScreen)
            {
                case MENU:
                {
                    DrawTexture(texLogoFlappyPlane, W/2 - texLogoFlappyPlane.width * 0.5f, 100, WHITE);

                    Extend(texButtonPlay, {W/2, H/2 + 70});
                    Extend(texButtonExit, {W/2, H/2 + 235});

                    if (CheckCollisionPointRec(GetMousePosition(), {W/2 - texButtonPlay.width * 0.5f, H/2 + 70 - texButtonPlay.height * 0.5f, (float)texButtonPlay.width, (float)texButtonPlay.height})) {
                        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                            CurrentScreen = SKIN;       
                        }
                        
                    }

                    if (CheckCollisionPointRec(GetMousePosition(), {W/2 - texButtonExit.width * 0.5f, H/2 + 235 - texButtonExit.width * 0.5f, (float)texButtonExit.width, (float)texButtonExit.height})) {
                        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                            shouldclose = true;
                        }
                    }

                } break;
                case SKIN:
                {
                    DrawTexture(texLogoSkin, W/2 - texLogoSkin.width * 0.5f, 100, WHITE);
                    float x = 250;
                    float y = H/2;
                    for (int i = 0; i <= 12; i += 4) {
                        Extend(texPlayer[i], {x, y});
                        if (CheckCollisionPointRec(GetMousePosition(), {x - texPlayer[i].width * 0.5f, y - texPlayer[i].height * 0.5f, (float)texPlayer[i].width, (float)texPlayer[i].height})) {
                            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                                skin_id = i/4;
                                CurrentScreen = GAMEPLAY;
                                obs.push_back(obstacles());
                            }
                        }
                        x += 250;
                    }
                    //DrawTexture(texObsDown, 250, 0, WHITE);
                    //DrawTexture(texObsUp, 250, H - texObsUp.height, WHITE);
                } break;
                case GAMEPLAY:
                {

                    if (FramesCounter >= (60/FramesSpeed)) {
                        FramesCounter = 0;
                        CurrentFrame++;
                        if (CurrentFrame >= 4) {
                            CurrentFrame = 0;
                        }
                    }

                    DrawTexturePro
                    (
                        texPlayer[skin_id * 4 + CurrentFrame], 
                        {0, 0, (float)texPlayer[skin_id * 4 + CurrentFrame].width, (float)texPlayer[skin_id * 4 + CurrentFrame].height},
                        {player_pos.x, player_pos.y, (float)texPlayer[skin_id * 4 + CurrentFrame].width, (float)texPlayer[skin_id * 4 + CurrentFrame].height},
                        {texPlayer[skin_id * 4 + CurrentFrame].width * 0.5f, texPlayer[skin_id * 4 + CurrentFrame].height * 0.5f},
                        player_rotation,
                        WHITE
                    );
                    
                    if (!hasStarted) {
                        if (FramesCounterTap >= (60/4)){
                            FramesCounterTap = 0;
                            CurrentFrameTap++;
                            if (CurrentFrameTap >= 2) {
                                CurrentFrameTap = 0;
                            }
                        }

                        if (CurrentFrameTap == 0) DrawTexture(texTap1, W/2 - texTap1.width * 0.5f, H/2 - texTap1.height * 0.5f, WHITE);
                        else DrawTexture(texTap2, W/2 - texTap2.width * 0.5f, H/2 - texTap2.height * 0.5f - 4, WHITE);

                        DrawTexture(texLogoGetReady, W/2 - texLogoGetReady.width * 0.5f, 100, WHITE);

                    }
                    else {
                        for (auto &it : obs) {
                            if (!it.active) continue;
                            DrawTexture(texObsDown, it.x, it.y1 - (float)texObsDown.height, WHITE);
                            //DrawTriangle(it.triDown.A, it.triDown.C, it.triDown.B, WHITE);
                            DrawTexture(texObsUp, it.x, it.y2, WHITE);
                            //DrawTriangle(it.triUp.A, it.triUp.B, it.triUp.C, WHITE);
                        }

                        const char *scoreText = TextFormat("Score %d", score);
                        int fontSize = 40;
                        Vector2 textSize = MeasureTextEx(wowsers, scoreText, fontSize, 3.0f);
                        DrawTextEx(wowsers, scoreText, {W/2 - textSize.x * 0.5f, 100}, fontSize, 3.0f, SKYBLUE);
                    }

                    //for (auto &it : corners) {
                    //    DrawCircle(it.x, it.y, 5.0f, RED);
                    //}

                } break;
                case END:
                {
                    DrawTexture(texLogoGameOver, W/2 - texLogoGameOver.width * 0.5f, 50, WHITE);
                    DrawRectangle(W/2 - 300, H/2 - 200, 600, 300, BROWN);
                    Extend(texButtonMenu, {246 + texButtonMenu.width * 0.5f, H/2 + 150 + texButtonMenu.height * 0.5f});
                    Extend(texButtonExit, {723 + texButtonExit.width * 0.5f, H/2 + 150 + texButtonExit.height * 0.5f});
                    if (CheckCollisionPointRec(GetMousePosition(), {246, H/2 + 100, (float)texButtonMenu.width, (float)texButtonMenu.height})) {
                        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                            CurrentScreen = MENU;
                            score = 0;
                            GameOver = false;
                            hasStarted = false;
                            skin_id = 0;
                            CurrentFrame = 0;
                            FramesCounter = 0;
                            FramesSpeed = 8;
                            CurrentFrameTap = 0;
                            FramesCounterTap = 0;
                            obs_speed = 500.0f;
                            player_rotation = 0;
                            gravity = 500.0f;
                            jump_speed = 400.0f;
                            jump_time = 0.3f;
                            hasjumped = false;
                            StopMusicStream(music_lose);
                            PlayMusicStream(music_background);
                            player_pos = {300, H/2};
                            obs.clear();
                        }
                    }
                    if (CheckCollisionPointRec(GetMousePosition(), {723, H/2 + 100, (float)texButtonExit.width, (float)texButtonExit.height})) {
                        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                            shouldclose = true;
                        }
                    }
                    if (score < 10) {
                        DrawCircle(W/2, H/2 - 123, 57, BLACK);
                    }
                    else if (score < 20) { 
                        DrawTexture(texMedalBronze, W/2 - texMedalBronze.width * 0.5f, H/2 - 180, WHITE);
                    }
                    else if (score < 30) {
                        DrawTexture(texMedalSilver, W/2 - texMedalSilver.width * 0.5f, H/2 - 180, WHITE);
                    }
                    else {
                        DrawTexture(texMedalGold, W/2 - texMedalGold.width * 0.5f, H/2 - 150, WHITE);
                    }
                    const char *scoreText = TextFormat("SCORE: %d", score);
                    int fontSize = 50;
                    Vector2 textSize = MeasureTextEx(wowsers, scoreText, fontSize, 3.0f);
                    DrawTextEx(wowsers, scoreText, {W/2 - textSize.x * 0.5f, H/2 - 50}, fontSize, 3.0f, SKYBLUE);
                    const char *highscoreText = TextFormat("HIGH SCORE: %d", high_score);
                    textSize = MeasureTextEx(wowsers, highscoreText, fontSize, 3.0f);
                    DrawTextEx(wowsers, highscoreText, {W/2 - textSize.x * 0.5f, H/2}, fontSize, 3.0f, SKYBLUE);
                    //DrawTexture(texButtonMenu, 246, H/2 + 150, WHITE);
                    //DrawTexture(texButtonExit, 723, H/2 + 150, WHITE);
                } break;
                default: break;
            }

            
            
            
        EndDrawing();
    }

    CloseWindow();
    return 0;
}