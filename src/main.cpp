#include <cstdlib>
#include <ctime>
#include "raylib.h"
#include "CombatSystem.hpp"
#include "hitbox.hpp"
#include "WeaponPickup.hpp"
#include "hud.hpp"

namespace
{
    // Gancho listo para sincronizar color de escenario / música según la ronda activa (1..3)
    Color GetRoundStageColor(int round)
    {
        switch (round)
        {
        case 1:
            return (Color){110, 116, 130, 255};
        case 2:
            return (Color){88, 102, 134, 255};
        case 3:
            return (Color){128, 86, 98, 255};
        default:
            return (Color){110, 116, 130, 255};
        }
    }

    void ClampPositionToScreen(Vector2 &pos, int screenWidth, int screenHeight)
    {
        if (pos.x < 0.0f)
            pos.x = 0.0f;
        if (pos.y < 0.0f)
            pos.y = 0.0f;
        if (pos.x > static_cast<float>(screenWidth) - 115.0f)
            pos.x = static_cast<float>(screenWidth) - 115.0f;
        if (pos.y > static_cast<float>(screenHeight) - 200.0f)
            pos.y = static_cast<float>(screenHeight) - 200.0f;
    }
} // namespace

int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const int screenWidth = 1600;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "Prueba 2P Local - Neon Sword Red");
    SetTargetFPS(60);

    // 1. Cargar assets
    AssetManager assetManager(101);
    LoadAssetsToTable(assetManager);

    Texture2D swordPickupIcon = LoadTexture("assets/sprites/character/Weapons/NSR/NeonSwordRed.png");
    SetTextureFilter(swordPickupIcon, TEXTURE_FILTER_POINT);

    Font hudFont = GetFontDefault();

    float p1StartX = screenWidth * 0.22f;
    float p1StartY = (screenHeight * 0.5f) - 100.0f;

    float p2StartX = screenWidth * 0.68f;
    float p2StartY = (screenHeight * 0.5f) - 100.0f;

    PlayerPosition = {p1StartX, p1StartY};
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    Player2Position = {p2StartX, p2StartY};
    Player2OffSet1 = Player2Position;
    Player2OffSet2 = Player2Position;

    // 2. Construir MoveSets (base + Neon Sword Red) para ambos jugadores
    MoveSetData moveSetData;
    MoveSetBase p1MoveBase = moveSetData.CharacterMoveSetDefault(assetManager, &PlayerPosition);
    MoveSetWeapons p1NsrMoves = moveSetData.NeonSwordRedMoves(assetManager, &PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);

    MoveSetBase p2MoveBase = moveSetData.CharacterMoveSetDefault(assetManager, &Player2Position);
    MoveSetWeapons p2NsrMoves = moveSetData.NeonSwordRedMoves(assetManager, &Player2Position, &Player2OffSet1, &Player2OffSet2);

    Weapon p1NeonSwordRed("NeonSwordRed", p1NsrMoves, 0, true);
    Weapon p2NeonSwordRed("NeonSwordRed", p2NsrMoves, 0, true);

    // Ambos jugadores arrancan desarmados y con energía en 0
    const int playerMaxHealth = 200;
    Player player1(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, p1MoveBase);
    player1.SetActualWeapon(Weapon1);

    Player player2(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, p2MoveBase);
    player2.SetActualWeapon(Weapon1);

    float p1Energy = 0.0f;
    float p2Energy = 0.0f;
    const float maxEnergy = 100.0f;

    // Cronómetro central de 3 rondas
    int currentRound = 1;
    const int maxRounds = 3;
    const float roundDuration = 60.0f;
    float roundTimer = roundDuration;

    // Hitstun corto (0.20s) + invulnerabilidad con titileo (1.0s) - Jugador 1
    float p1HitStunTimer = 0.0f;
    const float playerHitStunDuration = 0.20f;
    float p1InvulnTimer = 0.0f;
    const float playerInvulnDuration = 1.00f;
    float p1BlinkAccum = 0.0f;
    const float blinkInterval = 0.07f;
    bool drawP1Visible = true;
    bool p1UltimateReady = false;

    // Hitstun corto (0.20s) + invulnerabilidad con titileo (1.0s) - Jugador 2
    float p2HitStunTimer = 0.0f;
    float p2InvulnTimer = 0.0f;
    float p2BlinkAccum = 0.0f;
    bool drawP2Visible = true;
    bool p2UltimateReady = false;

    // Configurar instancias de Combat (P1: Flechas + UIO | P2: WASD + FGH)
    Combat p1Combat(&player1, 0, 0, false, 0.0f, false, 0);
    p1Combat.SetPositionPointers(&PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);
    p1Combat.SetControls(CombatControls{
        KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
        KEY_U, KEY_I, KEY_O});

    Combat p2Combat(&player2, 0, 0, true, 0.0f, false, 0);
    p2Combat.SetPositionPointers(&Player2Position, &Player2OffSet1, &Player2OffSet2);
    p2Combat.SetControls(CombatControls{
        KEY_W, KEY_S, KEY_A, KEY_D,
        KEY_F, KEY_G, KEY_H});

    // Pickup inicial de espada
    WeaponPickup weaponPickup(PickupType::SWORD, swordPickupIcon, 44.0f, 0.5f);
    weaponPickup.Spawn(screenWidth, screenHeight, {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});

    const float equipDuration = 15.0f;
    float p1WeaponTimer = 0.0f;
    float p2WeaponTimer = 0.0f;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        // Actualizar cronómetro y avance entre rondas (1 a 3)
        if (player1.GetHealth() > 0 && player2.GetHealth() > 0)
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

        // Timers de hitstun e invulnerabilidad - Jugador 1
        if (p1HitStunTimer > 0.0f)
        {
            p1HitStunTimer -= dt;
            if (p1HitStunTimer < 0.0f)
                p1HitStunTimer = 0.0f;
        }

        if (p1InvulnTimer > 0.0f)
        {
            p1InvulnTimer -= dt;
            if (p1InvulnTimer < 0.0f)
                p1InvulnTimer = 0.0f;

            p1BlinkAccum += dt;
            if (p1BlinkAccum >= blinkInterval)
            {
                p1BlinkAccum = 0.0f;
                drawP1Visible = !drawP1Visible;
            }
        }
        else
        {
            p1BlinkAccum = 0.0f;
            drawP1Visible = true;
        }

        // Timers de hitstun e invulnerabilidad - Jugador 2
        if (p2HitStunTimer > 0.0f)
        {
            p2HitStunTimer -= dt;
            if (p2HitStunTimer < 0.0f)
                p2HitStunTimer = 0.0f;
        }

        if (p2InvulnTimer > 0.0f)
        {
            p2InvulnTimer -= dt;
            if (p2InvulnTimer < 0.0f)
                p2InvulnTimer = 0.0f;

            p2BlinkAccum += dt;
            if (p2BlinkAccum >= blinkInterval)
            {
                p2BlinkAccum = 0.0f;
                drawP2Visible = !drawP2Visible;
            }
        }
        else
        {
            p2BlinkAccum = 0.0f;
            drawP2Visible = true;
        }

        // Temporizadores de arma equipada
        if (p1WeaponTimer > 0.0f)
        {
            p1WeaponTimer -= dt;
            if (p1WeaponTimer <= 0.0f)
            {
                p1WeaponTimer = 0.0f;
                player1.SetWeapon1(nullptr);
                player1.SetIsAttack(false);
            }
        }

        if (p2WeaponTimer > 0.0f)
        {
            p2WeaponTimer -= dt;
            if (p2WeaponTimer <= 0.0f)
            {
                p2WeaponTimer = 0.0f;
                player2.SetWeapon1(nullptr);
                player2.SetIsAttack(false);
            }
        }

        Vector2 p1Center = {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f};
        weaponPickup.Update(dt, screenWidth, screenHeight, p1Center);

        // Mantener a ambos jugadores dentro de los límites de pantalla
        ClampPositionToScreen(PlayerPosition, screenWidth, screenHeight);
        ClampPositionToScreen(Player2Position, screenWidth, screenHeight);

        // Sincronizar offsets base y orientación frente a frente cuando están neutros
        if (!player1.GetIsAttack() && p1HitStunTimer <= 0.0f)
        {
            PlayerOffSet1 = PlayerPosition;
            PlayerOffSet2 = PlayerPosition;
            p1Combat.SetFlipX(Player2Position.x < PlayerPosition.x);
        }

        if (!player2.GetIsAttack() && p2HitStunTimer <= 0.0f)
        {
            Player2OffSet1 = Player2Position;
            Player2OffSet2 = Player2Position;
            p2Combat.SetFlipX(PlayerPosition.x < Player2Position.x);
        }

        BeginDrawing();
        ClearBackground(GetRoundStageColor(currentRound));

        // Actualizar hurtboxes antes de revisar recogida del pickup
        p1Combat.UpdatePlayerHurtbox();
        p2Combat.UpdatePlayerHurtbox();

        weaponPickup.Draw();

        if (p1HitStunTimer <= 0.0f && weaponPickup.TryCollect(p1Combat.GetPlayerHurtbox().GetRect()))
        {
            player1.SetWeapon1(&p1NeonSwordRed);
            player1.SetActualWeapon(Weapon1);
            p1WeaponTimer = equipDuration;
        }
        else if (p2HitStunTimer <= 0.0f && weaponPickup.TryCollect(p2Combat.GetPlayerHurtbox().GetRect()))
        {
            player2.SetWeapon1(&p2NeonSwordRed);
            player2.SetActualWeapon(Weapon1);
            p2WeaponTimer = equipDuration;
        }

        // 1. Actualizar lógica y animaciones de ambos jugadores (sin dibujar aún)
        bool isP1Stunned = (p1HitStunTimer > 0.0f);
        if (isP1Stunned)
        {
            p1Combat.RenderStunnedPose();
        }
        else
        {
            p1Combat.UpdateMoveNSRPlayer1();
        }

        bool isP2Stunned = (p2HitStunTimer > 0.0f);
        if (isP2Stunned)
        {
            p2Combat.RenderStunnedPose();
        }
        else
        {
            p2Combat.UpdateMoveNSRPlayer1();
        }

        // 2. Renderizado por profundidad en eje Y (Z-sorting: mayor Y queda por delante)
        float p1DepthY = PlayerPosition.y + 200.0f;
        float p2DepthY = Player2Position.y + 200.0f;

        auto drawP1Sprite = [&]() {
            if (drawP1Visible)
            {
                p1Combat.DrawPlayer(isP1Stunned);
            }
        };

        auto drawP2Sprite = [&]() {
            if (drawP2Visible)
            {
                p2Combat.DrawPlayer(isP2Stunned);
            }
        };

        if (p1DepthY <= p2DepthY)
        {
            drawP1Sprite();
            drawP2Sprite();
        }
        else
        {
            drawP2Sprite();
            drawP1Sprite();
        }

        // Refrescar hurtboxes tras el movimiento del frame
        p1Combat.UpdatePlayerHurtbox();
        p2Combat.UpdatePlayerHurtbox();

        // Hitboxes y daño: Jugador 1 -> Jugador 2
        Move* p1CurrMv = p1Combat.GetCombatManager().GetCurrentMove();
        bool p1ChainingCombo = (player1.GetIsAttack() && p1CurrMv != nullptr && p1CurrMv != p1NsrMoves.Normal1);

        if (p1HitStunTimer <= 0.0f && (p2InvulnTimer <= 0.0f || p1ChainingCombo))
        {
            bool p1HitConnected = false;
            float p1GainedEnergy = 0.0f;

            p1Combat.UpdatePlayerHitboxes(dt, p2Combat.GetPlayerHurtbox().GetRect(), [&](float dmg, float energyGain) {
                int dmgInt = static_cast<int>(dmg);
                player2.DamageReceived(dmgInt);
                p1GainedEnergy += energyGain;
                p1HitConnected = true;
            });

            if (p1HitConnected)
            {
                if (p1Energy < maxEnergy)
                {
                    p1Energy += p1GainedEnergy;
                    if (p1Energy >= maxEnergy)
                    {
                        p1Energy = maxEnergy;
                        p1UltimateReady = true;
                    }
                }

                p2Combat.ForceNeutralOnHitStun();
                p2HitStunTimer = playerHitStunDuration;
                p2InvulnTimer = playerInvulnDuration;
                p2BlinkAccum = 0.0f;
                drawP2Visible = false;
            }
        }

        // Hitboxes y daño: Jugador 2 -> Jugador 1
        Move* p2CurrMv = p2Combat.GetCombatManager().GetCurrentMove();
        bool p2ChainingCombo = (player2.GetIsAttack() && p2CurrMv != nullptr && p2CurrMv != p2NsrMoves.Normal1);
        if (p2HitStunTimer <= 0.0f && (p1InvulnTimer <= 0.0f || p2ChainingCombo))
        {
            bool p2HitConnected = false;
            float p2GainedEnergy = 0.0f;

            p2Combat.UpdatePlayerHitboxes(dt, p1Combat.GetPlayerHurtbox().GetRect(), [&](float dmg, float energyGain) {
                int dmgInt = static_cast<int>(dmg);
                player1.DamageReceived(dmgInt);
                p2GainedEnergy += energyGain;
                p2HitConnected = true;
            });

            if (p2HitConnected)
            {
                if (p2Energy < maxEnergy)
                {
                    p2Energy += p2GainedEnergy;
                    if (p2Energy >= maxEnergy)
                    {
                        p2Energy = maxEnergy;
                        p2UltimateReady = true;
                    }
                }

                p1Combat.ForceNeutralOnHitStun();
                p1HitStunTimer = playerHitStunDuration;
                p1InvulnTimer = playerInvulnDuration;
                p1BlinkAccum = 0.0f;
                drawP1Visible = false;
            }
        }

        // Dibujar HUD principal con cronómetro central de 3 rondas
        bool p1HasWeapon = (player1.GetWeapon1() != nullptr && p1WeaponTimer > 0.0f);
        int p1ActiveSlot = (player1.GetActualWeapon() == Weapon2) ? 2 : 1;

        bool p2HasWeapon = (player2.GetWeapon1() != nullptr && p2WeaponTimer > 0.0f);
        int p2ActiveSlot = (player2.GetActualWeapon() == Weapon2) ? 2 : 1;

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
            "PLAYER 2",
            static_cast<float>(player2.GetHealth()),
            static_cast<float>(playerMaxHealth),
            p2Energy,
            maxEnergy,
            p2HasWeapon,
            p2ActiveSlot,
            (p2HasWeapon && p2ActiveSlot == 1) ? swordPickupIcon : Texture2D{},
            (p2HasWeapon && p2ActiveSlot == 2) ? swordPickupIcon : Texture2D{},
            p2WeaponTimer};

        HUD::Draw(screenWidth, screenHeight, leftHud, rightHud, hudFont, currentRound, maxRounds, roundTimer);

        // Línea compacta de depuración / ayuda de controles en modo 2P local
        DrawText(TextFormat("P1 Energia: %.0f/%.0f%s | P2 Energia: %.0f/%.0f%s",
                            p1Energy, maxEnergy, p1UltimateReady ? " [ULT]" : "",
                            p2Energy, maxEnergy, p2UltimateReady ? " [ULT]" : ""),
                 20, static_cast<int>(screenHeight * 0.18f), 18, YELLOW);
        DrawText("P1: Flechas + U(Arma) / I(Punch) / O(Back) | Combos: Der,Aba,Der+U / Der,Izq,Der+U",
                 20, static_cast<int>(screenHeight * 0.18f) + 24, 16, LIGHTGRAY);
        DrawText("P2: WASD + F(Arma) / G(Punch) / H(Back) | Combos: Adel,Aba,Adel+F / Adel,Atras,Adel+F",
                 20, static_cast<int>(screenHeight * 0.18f) + 44, 16, LIGHTGRAY);

        Move* currMv1 = p1Combat.GetCombatManager().GetCurrentMove();
int f1 = p1Combat.GetCombatManager().GetAnimState().CurrentFrame1;
Move* currMv2 = p2Combat.GetCombatManager().GetCurrentMove();
int f2 = p2Combat.GetCombatManager().GetAnimState().CurrentFrame1;

DrawText(TextFormat("P1: %s (F:%d, Atk:%d, Hit:%d) | P2: %s (F:%d, Atk:%d, Hit:%d)",
                    currMv1 ? currMv1->GetAtName().c_str() : "NONE",
                    f1, player1.GetIsAttack() ? 1 : 0, p1Combat.GetSwordHitApplied() ? 1 : 0,
                    currMv2 ? currMv2->GetAtName().c_str() : "NONE",
                    f2, player2.GetIsAttack() ? 1 : 0, p2Combat.GetSwordHitApplied() ? 1 : 0),
         20, static_cast<int>(screenHeight * 0.18f) + 66, 16, SKYBLUE);        
        EndDrawing();
    }

    if (swordPickupIcon.id != 0)
    {
        UnloadTexture(swordPickupIcon);
    }

    CloseWindow();
    return 0;
}