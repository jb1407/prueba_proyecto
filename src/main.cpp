#include <cstdlib>
#include <ctime>
#include "raylib.h"
#include "CombatSystem.hpp"
#include "enemyAI.hpp"
#include "hitbox.hpp"
#include "WeaponPickup.hpp"
#include "hud.hpp"
#include "menu.hpp"

namespace
{
    Color GetRoundStageColor(int round)
    {
        switch (round)
        {
        case 1:  return (Color){110, 116, 130, 255};
        case 2:  return (Color){88, 102, 134, 255};
        case 3:  return (Color){128, 86, 98, 255};
        default: return (Color){110, 116, 130, 255};
        }
    }

    void ClampPositionToScreen(Vector2 &pos, int screenWidth, int screenHeight)
    {
        if (pos.x < 0.0f) pos.x = 0.0f;
        if (pos.y < 0.0f) pos.y = 0.0f;
        if (pos.x > static_cast<float>(screenWidth) - 115.0f) pos.x = static_cast<float>(screenWidth) - 115.0f;
        if (pos.y > static_cast<float>(screenHeight) - 200.0f) pos.y = static_cast<float>(screenHeight) - 200.0f;
    }

    Difficulty MapDifficulty(int diffIndex)
    {
        if (diffIndex == 0) return Difficulty::EASY;
        if (diffIndex == 2) return Difficulty::HARD;
        return Difficulty::MEDIUM;
    }
} // namespace

int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const int screenWidth = 1600;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "Arena Fighter 2D");
    SetTargetFPS(60);

    AssetManager assetManager(101);
    LoadAssetsToTable(assetManager);

    Texture2D swordPickupIcon = LoadTexture("assets/sprites/character/Weapons/NSR/NeonSwordRed.png");
    SetTextureFilter(swordPickupIcon, TEXTURE_FILTER_POINT);

    Font hudFont = GetFontDefault();

    const float p1StartX = screenWidth * 0.22f;
    const float p1StartY = (screenHeight * 0.5f) - 100.0f;
    const float rivalStartX = screenWidth * 0.68f;
    const float rivalStartY = (screenHeight * 0.5f) - 100.0f;

    // 1. Vectores separados para Jugador 1
    PlayerPosition = {p1StartX, p1StartY};
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    // 2. Vectores separados para Jugador 2 (modo 2P local)
    Player2Position = {rivalStartX, rivalStartY};
    Player2OffSet1 = Player2Position;
    Player2OffSet2 = Player2Position;

    // MoveSets y arma para P1 y P2
    MoveSetData moveSetData;
    MoveSetBase p1MoveBase = moveSetData.CharacterMoveSetDefault(assetManager, &PlayerPosition);
    MoveSetWeapons p1NsrMoves = moveSetData.NeonSwordRedMoves(assetManager, &PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);

    MoveSetBase p2MoveBase = moveSetData.CharacterMoveSetDefault(assetManager, &Player2Position);
    MoveSetWeapons p2NsrMoves = moveSetData.NeonSwordRedMoves(assetManager, &Player2Position, &Player2OffSet1, &Player2OffSet2);

    Weapon p1NeonSwordRed("NeonSwordRed", p1NsrMoves, 0, true);
    Weapon p2NeonSwordRed("NeonSwordRed", p2NsrMoves, 0, true);

    const int playerMaxHealth = 200;
    const float maxEnergy = 100.0f;
    const int maxRounds = 3;
    const float roundDuration = 60.0f;
    const float playerHitStunDuration = 0.20f;
    const float playerInvulnDuration = 1.00f;
    const float blinkInterval = 0.07f;
    const float equipDuration = 15.0f;

    Player player1(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, p1MoveBase);
    player1.SetActualWeapon(Weapon1);

    Player player2(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, p2MoveBase);
    player2.SetActualWeapon(Weapon1);

    Combat p1Combat(&player1, 0, 0, false, 0.0f, false, 0);
    p1Combat.SetPositionPointers(&PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);
    p1Combat.SetControls(CombatControls{KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_U, KEY_I, KEY_O});

    Combat p2Combat(&player2, 0, 0, true, 0.0f, false, 0);
    p2Combat.SetPositionPointers(&Player2Position, &Player2OffSet1, &Player2OffSet2);
    p2Combat.SetControls(CombatControls{KEY_W, KEY_S, KEY_A, KEY_D, KEY_F, KEY_G, KEY_H});

    // 3. Instancia separada para Enemigo / Bot (modo 1P vs Bot)
    EnemyAI enemyAI(rivalStartX, rivalStartY, assetManager, Difficulty::MEDIUM);

    WeaponPickup weaponPickup(PickupType::SWORD, swordPickupIcon, 44.0f, 0.5f);

    int p1BotHitCount = 0;
    float p1BotHitFlashTimer = 0.0f;

    // Estado del menú, modo de juego y pausa
    GameScreen currentScreen = SCREEN_MAIN_MENU;
    int selectedDifficulty = 1; // 0: Facil, 1: Medio, 2: Dificil
    bool esDosJugadores = false;
    float loadingTimer = 0.0f;
    bool isPaused = false;

    int currentRound = 1;
    float roundTimer = roundDuration;

    float p1Energy = 0.0f;
    float p1HitStunTimer = 0.0f;
    float p1InvulnTimer = 0.0f;
    float p1BlinkAccum = 0.0f;
    bool drawP1Visible = true;
    bool p1UltimateReady = false;
    float p1WeaponTimer = 0.0f;

    float p2Energy = 0.0f;
    float p2HitStunTimer = 0.0f;
    float p2InvulnTimer = 0.0f;
    float p2BlinkAccum = 0.0f;
    bool drawP2Visible = true;
    bool p2UltimateReady = false;
    float p2WeaponTimer = 0.0f;

    auto resetMatchState = [&]() {
        currentRound = 1;
        roundTimer = roundDuration;
        isPaused = false;

        PlayerPosition = {p1StartX, p1StartY};
        PlayerOffSet1 = PlayerPosition;
        PlayerOffSet2 = PlayerPosition;

        Player2Position = {rivalStartX, rivalStartY};
        Player2OffSet1 = Player2Position;
        Player2OffSet2 = Player2Position;

        p1Energy = 0.0f;
        p1HitStunTimer = 0.0f;
        p1InvulnTimer = 0.0f;
        p1BlinkAccum = 0.0f;
        drawP1Visible = true;
        p1UltimateReady = false;
        p1WeaponTimer = 0.0f;
        player1.SetWeapon1(nullptr);
        player1.SetIsAttack(false);
        p1Combat.ForceNeutralOnHitStun();

        p2Energy = 0.0f;
        p2HitStunTimer = 0.0f;
        p2InvulnTimer = 0.0f;
        p2BlinkAccum = 0.0f;
        drawP2Visible = true;
        p2UltimateReady = false;
        p2WeaponTimer = 0.0f;
        player2.SetWeapon1(nullptr);
        player2.SetIsAttack(false);
        p2Combat.ForceNeutralOnHitStun();

        if (!esDosJugadores) {
            enemyAI.~EnemyAI();
            new (&enemyAI) EnemyAI(rivalStartX, rivalStartY, assetManager, MapDifficulty(selectedDifficulty));
        }

        weaponPickup.Spawn(screenWidth, screenHeight, {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});
    };

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        if (currentScreen != SCREEN_GAME_PLAYING)
        {
            ActualizarMenu(&currentScreen, &selectedDifficulty, &esDosJugadores);

            if (currentScreen == SCREEN_LOADING)
            {
                if (loadingTimer <= 0.0f)
                {
                    loadingTimer = 0.45f;
                }
                else
                {
                    loadingTimer -= dt;
                    if (loadingTimer <= 0.0f)
                    {
                        loadingTimer = 0.0f;
                        resetMatchState();
                        currentScreen = SCREEN_GAME_PLAYING;
                    }
                }

                BeginDrawing();
                ClearBackground((Color){15, 15, 18, 255});
                const char* msg = esDosJugadores ? "CARGANDO MODO 2 JUGADORES..." : "CARGANDO MODO 1 JUGADOR (VS BOT)...";
                DrawText(msg, screenWidth / 2 - MeasureText(msg, 34) / 2, screenHeight / 2 - 17, 34, (Color){245, 220, 40, 255});
                EndDrawing();
                continue;
            }

            // DibujarMenu ya gestiona BeginDrawing/EndDrawing en menu.cpp
            DibujarMenu(currentScreen, selectedDifficulty);
            continue;
        }

        // --- SCREEN_GAME_PLAYING ---
        if (IsKeyPressed(KEY_SPACE))
        {
            isPaused = !isPaused;
        }

        if (!isPaused)
        {
            float rivalCurrentHealth = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
            if (player1.GetHealth() > 0 && rivalCurrentHealth > 0.0f)
            {
                roundTimer -= dt;
                if (roundTimer <= 0.0f)
                {
                    if (currentRound < maxRounds)
                    {
                        currentRound++;
                        roundTimer = roundDuration;
                    }
                    else
                    {
                        roundTimer = 0.0f;
                    }
                }
            }

            if (p1HitStunTimer > 0.0f) { p1HitStunTimer -= dt; if (p1HitStunTimer < 0.0f) p1HitStunTimer = 0.0f; }
            if (p1InvulnTimer > 0.0f)
            {
                p1InvulnTimer -= dt;
                if (p1InvulnTimer < 0.0f) p1InvulnTimer = 0.0f;
                p1BlinkAccum += dt;
                if (p1BlinkAccum >= blinkInterval) { p1BlinkAccum = 0.0f; drawP1Visible = !drawP1Visible; }
            }
            else { p1BlinkAccum = 0.0f; drawP1Visible = true; }

            if (p1WeaponTimer > 0.0f)
            {
                p1WeaponTimer -= dt;
                if (p1WeaponTimer <= 0.0f) { p1WeaponTimer = 0.0f; player1.SetWeapon1(nullptr); player1.SetIsAttack(false); }
            }

            if (esDosJugadores)
            {
                if (p2HitStunTimer > 0.0f) { p2HitStunTimer -= dt; if (p2HitStunTimer < 0.0f) p2HitStunTimer = 0.0f; }
                if (p2InvulnTimer > 0.0f)
                {
                    p2InvulnTimer -= dt;
                    if (p2InvulnTimer < 0.0f) p2InvulnTimer = 0.0f;
                    p2BlinkAccum += dt;
                    if (p2BlinkAccum >= blinkInterval) { p2BlinkAccum = 0.0f; drawP2Visible = !drawP2Visible; }
                }
                else { p2BlinkAccum = 0.0f; drawP2Visible = true; }

                if (p2WeaponTimer > 0.0f)
                {
                    p2WeaponTimer -= dt;
                    if (p2WeaponTimer <= 0.0f) { p2WeaponTimer = 0.0f; player2.SetWeapon1(nullptr); player2.SetIsAttack(false); }
                }
            }

            Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};
            weaponPickup.Update(dt, screenWidth, screenHeight, p1Center);
            ClampPositionToScreen(PlayerPosition, screenWidth, screenHeight);

            if (!player1.GetIsAttack() && p1HitStunTimer <= 0.0f)
            {
                PlayerOffSet1 = PlayerPosition;
                PlayerOffSet2 = PlayerPosition;
                float rivalX = esDosJugadores ? Player2Position.x : enemyAI.GetPosition().x;
                p1Combat.SetFlipX(rivalX < PlayerPosition.x);
            }

            if (esDosJugadores)
            {
                ClampPositionToScreen(Player2Position, screenWidth, screenHeight);
                if (!player2.GetIsAttack() && p2HitStunTimer <= 0.0f)
                {
                    Player2OffSet1 = Player2Position;
                    Player2OffSet2 = Player2Position;
                    p2Combat.SetFlipX(PlayerPosition.x < Player2Position.x);
                }
            }
        }

        BeginDrawing();
        ClearBackground(GetRoundStageColor(currentRound));

        p1Combat.UpdatePlayerHurtbox();
        if (esDosJugadores) p2Combat.UpdatePlayerHurtbox();

        weaponPickup.Draw();

        if (!isPaused)
        {
            if (p1HitStunTimer <= 0.0f && weaponPickup.TryCollect(p1Combat.GetPlayerHurtbox().GetRect()))
            {
                player1.SetWeapon1(&p1NeonSwordRed);
                player1.SetActualWeapon(Weapon1);
                p1WeaponTimer = equipDuration;
            }
            else if (esDosJugadores && p2HitStunTimer <= 0.0f && weaponPickup.TryCollect(p2Combat.GetPlayerHurtbox().GetRect()))
            {
                player2.SetWeapon1(&p2NeonSwordRed);
                player2.SetActualWeapon(Weapon1);
                p2WeaponTimer = equipDuration;
            }
            else if (!esDosJugadores && !enemyAI.HasWeapon() && weaponPickup.TryCollect({enemyAI.GetPosition().x, enemyAI.GetPosition().y, 115.0f, 200.0f}))
            {
                enemyAI.EquipWeapon(equipDuration);
            }

            bool isP1Stunned = (p1HitStunTimer > 0.0f);
            if (isP1Stunned) p1Combat.RenderStunnedPose();
            else p1Combat.UpdateMoveNSRPlayer1();

            Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};

            if (esDosJugadores)
            {
                bool isP2Stunned = (p2HitStunTimer > 0.0f);
                if (isP2Stunned) p2Combat.RenderStunnedPose();
                else p2Combat.UpdateMoveNSRPlayer1();

                float p1DepthY = PlayerPosition.y + 200.0f;
                float p2DepthY = Player2Position.y + 200.0f;

                auto drawP1 = [&]() { if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned); };
                auto drawP2 = [&]() { if (drawP2Visible) p2Combat.DrawPlayer(isP2Stunned); };

                if (p1DepthY <= p2DepthY) { drawP1(); drawP2(); }
                else { drawP2(); drawP1(); }

                p1Combat.UpdatePlayerHurtbox();
                p2Combat.UpdatePlayerHurtbox();

                // P1 -> P2
                Move* p1CurrMv = p1Combat.GetCombatManager().GetCurrentMove();
                bool p1ChainingCombo = (player1.GetIsAttack() && p1CurrMv != nullptr && p1CurrMv != p1NsrMoves.Normal1);
                if (p1HitStunTimer <= 0.0f && (p2InvulnTimer <= 0.0f || p1ChainingCombo))
                {
                    bool p1HitConnected = false;
                    float p1GainedEnergy = 0.0f;
                    p1Combat.UpdatePlayerHitboxes(dt, p2Combat.GetPlayerHurtbox().GetRect(), [&](float dmg, float energyGain) {
                        player2.DamageReceived(static_cast<int>(dmg));
                        p1GainedEnergy += energyGain;
                        p1HitConnected = true;
                    });
                    if (p1HitConnected)
                    {
                        if (p1Energy < maxEnergy) { p1Energy += p1GainedEnergy; if (p1Energy >= maxEnergy) { p1Energy = maxEnergy; p1UltimateReady = true; } }
                        p2Combat.ForceNeutralOnHitStun();
                        p2HitStunTimer = playerHitStunDuration;
                        p2InvulnTimer = playerInvulnDuration;
                        p2BlinkAccum = 0.0f;
                        drawP2Visible = false;
                    }
                }

                // P2 -> P1
                Move* p2CurrMv = p2Combat.GetCombatManager().GetCurrentMove();
                bool p2ChainingCombo = (player2.GetIsAttack() && p2CurrMv != nullptr && p2CurrMv != p2NsrMoves.Normal1);
                if (p2HitStunTimer <= 0.0f && (p1InvulnTimer <= 0.0f || p2ChainingCombo))
                {
                    bool p2HitConnected = false;
                    float p2GainedEnergy = 0.0f;
                    p2Combat.UpdatePlayerHitboxes(dt, p1Combat.GetPlayerHurtbox().GetRect(), [&](float dmg, float energyGain) {
                        player1.DamageReceived(static_cast<int>(dmg));
                        p2GainedEnergy += energyGain;
                        p2HitConnected = true;
                    });
                    if (p2HitConnected)
                    {
                        if (p2Energy < maxEnergy) { p2Energy += p2GainedEnergy; if (p2Energy >= maxEnergy) { p2Energy = maxEnergy; p2UltimateReady = true; } }
                        p1Combat.ForceNeutralOnHitStun();
                        p1HitStunTimer = playerHitStunDuration;
                        p1InvulnTimer = playerInvulnDuration;
                        p1BlinkAccum = 0.0f;
                        drawP1Visible = false;
                    }
                }
            }
            else
            {
                Vector2 rivalCenter = {enemyAI.GetPosition().x + 57.5f, enemyAI.GetPosition().y + 100.0f};
                enemyAI.Update(p1Center, player1.GetIsAttack(), screenWidth, screenHeight, false, {0.0f, 0.0f});
                enemyAI.UpdateAttackHitbox(p1Center);

                float p1DepthY = PlayerPosition.y + 200.0f;
                float botDepthY = enemyAI.GetPosition().y + 200.0f;

                if (p1DepthY <= botDepthY)
                {
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                    enemyAI.DrawEnemy();
                }
                else
                {
                    enemyAI.DrawEnemy();
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                }

                p1Combat.UpdatePlayerHurtbox();
                Rectangle botHurtbox = {enemyAI.GetPosition().x, enemyAI.GetPosition().y, 115.0f, 200.0f};

                // P1 -> Bot
                if (p1HitStunTimer <= 0.0f)
                {
                    bool p1HitConnected = false;
                    float p1GainedEnergy = 0.0f;
                    p1Combat.UpdatePlayerHitboxes(dt, botHurtbox, [&](float dmg, float energyGain) {
                        enemyAI.TakeDamage(dmg);
                        p1GainedEnergy += energyGain;
                        p1HitConnected = true;
                    });
                    if (p1HitConnected)
                    {
                        p1BotHitCount++;
                        p1BotHitFlashTimer = 0.35f;

                        if (p1Energy < maxEnergy) { p1Energy += p1GainedEnergy; if (p1Energy >= maxEnergy) { p1Energy = maxEnergy; p1UltimateReady = true; } }
                        p2InvulnTimer = playerInvulnDuration;
                    }
                }

                // Bot -> P1
                if (p1InvulnTimer <= 0.0f)
                {
                    int botDmg = 0;
                    float botEnergyGain = 0.0f;
                    if (enemyAI.TryApplyAttackHit(p1Combat.GetPlayerHurtbox().GetRect(), botDmg, botEnergyGain))
                    {
                        player1.DamageReceived(botDmg);
                        if (p2Energy < maxEnergy) { p2Energy += botEnergyGain; if (p2Energy >= maxEnergy) { p2Energy = maxEnergy; p2UltimateReady = true; } }
                        p1Combat.ForceNeutralOnHitStun();
                        p1HitStunTimer = playerHitStunDuration;
                        p1InvulnTimer = playerInvulnDuration;
                        p1BlinkAccum = 0.0f;
                        drawP1Visible = false;
                    }
                }
                (void)rivalCenter;
            }
        }
        else
        {
            // En pausa: dibujar personajes en su pose actual sin avanzar simulación
            bool isP1Stunned = (p1HitStunTimer > 0.0f);
            if (esDosJugadores)
            {
                bool isP2Stunned = (p2HitStunTimer > 0.0f);
                float p1DepthY = PlayerPosition.y + 200.0f;
                float p2DepthY = Player2Position.y + 200.0f;

                auto drawP1 = [&]() { if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned); };
                auto drawP2 = [&]() { if (drawP2Visible) p2Combat.DrawPlayer(isP2Stunned); };

                if (p1DepthY <= p2DepthY) { drawP1(); drawP2(); }
                else { drawP2(); drawP1(); }
            }
            else
            {
                float p1DepthY = PlayerPosition.y + 200.0f;
                float botDepthY = enemyAI.GetPosition().y + 200.0f;

                if (p1DepthY <= botDepthY)
                {
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                    enemyAI.DrawEnemy();
                }
                else
                {
                    enemyAI.DrawEnemy();
                    if (drawP1Visible) p1Combat.DrawPlayer(isP1Stunned);
                }
            }
        }

        bool p1HasWeapon = (player1.GetWeapon1() != nullptr && p1WeaponTimer > 0.0f);
        int p1ActiveSlot = (player1.GetActualWeapon() == Weapon2) ? 2 : 1;

        bool p2HasWeapon = esDosJugadores ? (player2.GetWeapon1() != nullptr && p2WeaponTimer > 0.0f) : enemyAI.HasWeapon();
        int p2ActiveSlot = esDosJugadores ? ((player2.GetActualWeapon() == Weapon2) ? 2 : 1) : 1;
        float p2HealthHud = esDosJugadores ? static_cast<float>(player2.GetHealth()) : enemyAI.GetHealth();
        float p2WeaponHudTimer = esDosJugadores ? p2WeaponTimer : enemyAI.GetWeaponTimer();

        FighterHUDState leftHud{
            "PLAYER 1",
            static_cast<float>(player1.GetHealth()),
            static_cast<float>(playerMaxHealth),
            p1Energy,
            maxEnergy,
            p1HasWeapon,
            p1ActiveSlot,
            (p1HasWeapon && p1ActiveSlot == 1) ? swordPickupIcon : Texture2D{},
            (p1HasWeapon && p1ActiveSlot == 2) ? swordPickupIcon : Texture2D{},
            p1WeaponTimer};

        FighterHUDState rightHud{
            esDosJugadores ? "PLAYER 2" : "CPU",
            p2HealthHud,
            static_cast<float>(playerMaxHealth),
            p2Energy,
            maxEnergy,
            p2HasWeapon,
            p2ActiveSlot,
            (p2HasWeapon && p2ActiveSlot == 1) ? swordPickupIcon : Texture2D{},
            (p2HasWeapon && p2ActiveSlot == 2) ? swordPickupIcon : Texture2D{},
            p2WeaponHudTimer};

        HUD::Draw(screenWidth, screenHeight, leftHud, rightHud, hudFont, currentRound, maxRounds, roundTimer);

        DrawText(esDosJugadores ? "MODO: 2P LOCAL" : TextFormat("MODO: 1P VS BOT (DIF %d)", selectedDifficulty),
                 20, static_cast<int>(screenHeight * 0.18f), 18, YELLOW);

        if (!esDosJugadores)
        {
            if (!isPaused && p1BotHitFlashTimer > 0.0f) p1BotHitFlashTimer -= dt;

            Move* currP1Move = p1Combat.GetCombatManager().GetCurrentMove();
            const char* moveName = (currP1Move != nullptr) ? currP1Move->GetAtName().c_str() : "NONE";
            bool hasSword = (player1.GetWeapon1() != nullptr && p1WeaponTimer > 0.0f);

            DrawText(
                TextFormat(
                    "P1->BOT | Arma:%s (%.1fs) | Mov:%s | Atk:%d | InvP2:%.2f | Hits:%d %s",
                    hasSword ? "SI" : "NO",
                    p1WeaponTimer,
                    moveName,
                    player1.GetIsAttack() ? 1 : 0,
                    p2InvulnTimer,
                    p1BotHitCount,
                    (p1BotHitFlashTimer > 0.0f) ? "[HIT!]" : ""
                ),
                20,
                static_cast<int>(screenHeight * 0.22f),
                18,
                (p1BotHitFlashTimer > 0.0f) ? GREEN : RAYWHITE
            );
        }

        if (isPaused)
        {
            // Fondo negro semitransparente para ver parte de la escena detrás
            DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 125});

            // Recuadro central semitransparente
            Rectangle pausePanel = {
                screenWidth * 0.5f - 175.0f,
                screenHeight * 0.5f - 175.0f,
                350.0f,
                350.0f
            };

            DrawRectangleRec(pausePanel, (Color){12, 14, 20, 185});
            DrawRectangleLinesEx(pausePanel, 3.0f, (Color){245, 220, 40, 215});

            // Signo de pausa: círculo + dos barras verticales en el centro
            Vector2 iconCenter = { screenWidth * 0.5f, screenHeight * 0.5f - 12.0f };
            float radius = 76.0f;

            DrawCircleLines((int)iconCenter.x, (int)iconCenter.y, radius, (Color){240, 240, 245, 225});
            DrawCircleLines((int)iconCenter.x, (int)iconCenter.y, radius - 2.0f, (Color){240, 240, 245, 225});

            float barWidth = 20.0f;
            float barHeight = 74.0f;
            float barSpacing = 16.0f;

            Rectangle leftBar = {
                iconCenter.x - (barSpacing * 0.5f + barWidth),
                iconCenter.y - barHeight * 0.5f,
                barWidth,
                barHeight
            };
            Rectangle rightBar = {
                iconCenter.x + (barSpacing * 0.5f),
                iconCenter.y - barHeight * 0.5f,
                barWidth,
                barHeight
            };

            DrawRectangleRec(leftBar, (Color){245, 220, 40, 235});
            DrawRectangleRec(rightBar, (Color){245, 220, 40, 235});

            const char* label = "PAUSA";
            DrawText(
                label,
                static_cast<int>(screenWidth * 0.5f) - MeasureText(label, 20) / 2,
                static_cast<int>(pausePanel.y + pausePanel.height - 42.0f),
                20,
                (Color){235, 235, 240, 225}
            );
        }

        EndDrawing();
    }

    if (swordPickupIcon.id != 0)
    {
        UnloadTexture(swordPickupIcon);
    }

    CloseWindow();
    return 0;
}