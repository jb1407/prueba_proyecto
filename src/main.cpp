#include <cstdlib>
#include <ctime>
#include <memory>
#include "raylib.h"
#include "CombatSystem.hpp"
#include "enemyAI.hpp"
#include "hitbox.hpp"
#include "WeaponPickup.hpp"
#include "hud.hpp"

namespace
{
    const char *ActionToString(AIAction action)
    {
        switch (action)
        {
        case AIAction::IDLE:
            return "IDLE";
        case AIAction::APPROACH:
            return "APPROACH";
        case AIAction::SEEK_PICKUP:
            return "SEEK_PICKUP";
        case AIAction::DASH_FORWARD:
            return "DASH_FORWARD";
        case AIAction::RETREAT:
            return "RETREAT";
        case AIAction::ATTACK_LIGHT:
            return "ATTACK_LIGHT";
        case AIAction::ATTACK_HEAVY:
            return "ATTACK_HEAVY";
        case AIAction::BLOCK:
            return "BLOCK";
        case AIAction::ATTACK_PUNCH:
            return "ATTACK_PUNCH";
        case AIAction::SPECIAL_1:
            return "SPECIAL_1 (CrimsonOrbit)";
        case AIAction::SPECIAL_2:
            return "SPECIAL_2 (NeonBurst)";
        default:
            return "UNKNOWN";
        }
    }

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
} // namespace

int main()
{
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const int screenWidth = 1600;
    const int screenHeight = 900;

    InitWindow(screenWidth, screenHeight, "Prueba EnemyAI - Neon Sword Red");
    SetTargetFPS(60);

    // 1. Cargar assets
    AssetManager assetManager(101);
    LoadAssetsToTable(assetManager);

    Texture2D swordPickupIcon = LoadTexture("assets/sprites/character/Weapons/NSR/NeonSwordRed.png");
    SetTextureFilter(swordPickupIcon, TEXTURE_FILTER_POINT);

    Font hudFont = GetFontDefault();

    float playerStartX = screenWidth * 0.22f;
    float playerStartY = (screenHeight * 0.5f) - 100.0f;

    float enemyStartX = screenWidth * 0.68f;
    float enemyStartY = (screenHeight * 0.5f) - 100.0f;

    PlayerPosition = {playerStartX, playerStartY};
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    // 2. Construir MoveSets (base + Neon Sword Red)
    MoveSetData moveSetData;
    MoveSetBase playerMoveBase = moveSetData.CharacterMoveSetDefault(assetManager, &PlayerPosition);
    MoveSetWeapons nsrMoves = moveSetData.NeonSwordRedMoves(assetManager, &PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);

    Weapon neonSwordRed("NeonSwordRed", nsrMoves, 0, true);

    // Jugador arranca desarmado y con energía en 0
    const int playerMaxHealth = 200;
    Player player(playerMaxHealth, 0, playerMaxHealth, 0, nullptr, nullptr, false, playerMoveBase);
    player.SetActualWeapon(Weapon1);

    float playerEnergy = 0.0f;
    float enemyEnergy = 0.0f;
    const float maxEnergy = 100.0f;

    // Cronómetro central de 3 rondas
    int currentRound = 1;
    const int maxRounds = 3;
    const float roundDuration = 60.0f;
    float roundTimer = roundDuration;

    // Hitstun corto (0.20s) + invulnerabilidad con titileo (1.0s)
    float playerHitStunTimer = 0.0f;
    const float playerHitStunDuration = 0.20f;
    float playerInvulnTimer = 0.0f;
    const float playerInvulnDuration = 1.00f;
    float blinkAccum = 0.0f;
    const float blinkInterval = 0.07f;
    bool drawPlayerVisible = true;

    bool ultimateReady = false;

    Combat playerCombat(&player, 0, 0, false, 0.0f, false, 0);

    // Pickup inicial de espada
    WeaponPickup weaponPickup(PickupType::SWORD, swordPickupIcon, 44.0f, 0.5f);
    weaponPickup.Spawn(screenWidth, screenHeight, {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});

    const float equipDuration = 15.0f;
    float playerWeaponTimer = 0.0f;

    Difficulty currentDiff = Difficulty::HARD;
    auto enemy = std::make_unique<EnemyAI>(enemyStartX, enemyStartY, assetManager, currentDiff);

    Hitbox enemyHurtbox(enemy->GetPosition().x, enemy->GetPosition().y, 115.0f, 200.0f, true);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        // Actualizar cronómetro y avance entre rondas (1 a 3)
        if (player.GetHealth() > 0 && enemy->GetHealth() > 0.0f)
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

        if (playerHitStunTimer > 0.0f)
        {
            playerHitStunTimer -= dt;
            if (playerHitStunTimer < 0.0f)
                playerHitStunTimer = 0.0f;
        }

        if (playerInvulnTimer > 0.0f)
        {
            playerInvulnTimer -= dt;
            if (playerInvulnTimer < 0.0f)
                playerInvulnTimer = 0.0f;

            blinkAccum += dt;
            if (blinkAccum >= blinkInterval)
            {
                blinkAccum = 0.0f;
                drawPlayerVisible = !drawPlayerVisible;
            }
        }
        else
        {
            blinkAccum = 0.0f;
            drawPlayerVisible = true;
        }

        // Actualizar temporizador del arma equipada del jugador
        if (playerWeaponTimer > 0.0f)
        {
            playerWeaponTimer -= dt;
            if (playerWeaponTimer <= 0.0f)
            {
                playerWeaponTimer = 0.0f;
                player.SetWeapon1(nullptr);
                player.SetIsAttack(false);
            }
        }

        Vector2 playerCenter = {
            PlayerPosition.x + 57.5f,
            PlayerPosition.y + 100.0f};

        // Actualizar reaparición del pickup
        weaponPickup.Update(dt, screenWidth, screenHeight, playerCenter);

        if (IsKeyPressed(KEY_ONE))
        {
            currentDiff = Difficulty::EASY;
            enemy = std::make_unique<EnemyAI>(enemy->GetPosition().x, enemy->GetPosition().y, assetManager, currentDiff);
        }
        else if (IsKeyPressed(KEY_TWO))
        {
            currentDiff = Difficulty::MEDIUM;
            enemy = std::make_unique<EnemyAI>(enemy->GetPosition().x, enemy->GetPosition().y, assetManager, currentDiff);
        }
        else if (IsKeyPressed(KEY_THREE))
        {
            currentDiff = Difficulty::HARD;
            enemy = std::make_unique<EnemyAI>(enemy->GetPosition().x, enemy->GetPosition().y, assetManager, currentDiff);
        }

        // Mantener al jugador dentro de los límites de pantalla
        if (PlayerPosition.x < 0.0f)
            PlayerPosition.x = 0.0f;
        if (PlayerPosition.y < 0.0f)
            PlayerPosition.y = 0.0f;
        if (PlayerPosition.x > (float)screenWidth - 115.0f)
            PlayerPosition.x = (float)screenWidth - 115.0f;
        if (PlayerPosition.y > (float)screenHeight - 200.0f)
            PlayerPosition.y = (float)screenHeight - 200.0f;

        if (!player.GetIsAttack() && playerHitStunTimer <= 0.0f)
        {
            PlayerOffSet1 = PlayerPosition;
            PlayerOffSet2 = PlayerPosition;
            playerCombat.SetFlipX(enemy->GetPosition().x < PlayerPosition.x);
        }

        playerCenter = {
            PlayerPosition.x + 57.5f,
            PlayerPosition.y + 100.0f};

        BeginDrawing();
        ClearBackground(GetRoundStageColor(currentRound));

        // Actualizar hurtboxes antes de revisar recogida del pickup
        playerCombat.UpdatePlayerHurtbox();

        bool isEnemyRetreating = (enemy->GetCurrentAction() == AIAction::RETREAT);
        float enemyHurtboxHeight = isEnemyRetreating ? 100.0f : 200.0f;
        float enemyHurtboxOffsetY = isEnemyRetreating ? 100.0f : 0.0f;
        enemyHurtbox = Hitbox(enemy->GetPosition().x, enemy->GetPosition().y + enemyHurtboxOffsetY, 115.0f, enemyHurtboxHeight, true);

        // Dibujar pickup y comprobar recogida (jugador o enemigo)
        weaponPickup.Draw();

        if (playerHitStunTimer <= 0.0f && weaponPickup.TryCollect(playerCombat.GetPlayerHurtbox().GetRect()))
        {
            player.SetWeapon1(&neonSwordRed);
            player.SetActualWeapon(Weapon1);
            playerWeaponTimer = equipDuration;
        }
        else if (weaponPickup.TryCollect(enemyHurtbox.GetRect()))
        {
            enemy->EquipWeapon(equipDuration);
        }

        // 1. Actualizar lógica y animaciones de jugador y enemigo (sin dibujar aún)
        bool isPlayerStunned = (playerHitStunTimer > 0.0f);
        if (isPlayerStunned)
        {
            playerCombat.RenderStunnedPose();
        }
        else
        {
            playerCombat.UpdateMoveNSRPlayer1();
        }

        enemy->Update(playerCenter, player.GetIsAttack(), screenWidth, screenHeight,
                      weaponPickup.IsActive(), weaponPickup.GetPosition());

        // 2. Renderizado por profundidad en eje Y (Z-sorting: mayor Y queda por delante)
        float playerDepthY = PlayerPosition.y + 200.0f;
        float enemyDepthY = enemy->GetPosition().y + 200.0f;

        auto drawPlayerSprite = [&]() {
            if (drawPlayerVisible)
            {
                playerCombat.DrawPlayer(isPlayerStunned);
            }
        };

        auto drawEnemySprite = [&]() {
            enemy->DrawEnemy();
        };

        if (playerDepthY <= enemyDepthY)
        {
            drawPlayerSprite();
            drawEnemySprite();
        }
        else
        {
            drawEnemySprite();
            drawPlayerSprite();
        }

        // Refrescar hurtbox del enemigo tras su movimiento del frame
        playerCombat.UpdatePlayerHurtbox();
        isEnemyRetreating = (enemy->GetCurrentAction() == AIAction::RETREAT);
        enemyHurtboxHeight = isEnemyRetreating ? 100.0f : 200.0f;
        enemyHurtboxOffsetY = isEnemyRetreating ? 100.0f : 0.0f;
        enemyHurtbox = Hitbox(enemy->GetPosition().x, enemy->GetPosition().y + enemyHurtboxOffsetY, 115.0f, enemyHurtboxHeight, true);

        // Hitboxes y daño del jugador (solo si no está en hitstun)
        bool hitConnectedThisFrame = false;
        float gainedPlayerEnergy = 0.0f;
        if (playerHitStunTimer <= 0.0f)
        {
            playerCombat.UpdatePlayerHitboxes(dt, enemyHurtbox.GetRect(), [&](float dmg, float energyGain) {
                enemy->TakeDamage(dmg);
                gainedPlayerEnergy += energyGain;
                hitConnectedThisFrame = true;
            });
        }

        if (hitConnectedThisFrame && playerEnergy < maxEnergy)
        {
            playerEnergy += gainedPlayerEnergy;
            if (playerEnergy >= maxEnergy)
            {
                playerEnergy = maxEnergy;
                ultimateReady = true;
            }
        }

        // Hitbox y daño del enemigo hacia el jugador (con hitstun + invulnerabilidad)
        enemy->UpdateAttackHitbox(playerCenter);
        int enemyDamage = 0;
        float enemyEnergyGain = 0.0f;
        if (playerInvulnTimer <= 0.0f && enemy->TryApplyAttackHit(playerCombat.GetPlayerHurtbox().GetRect(), enemyDamage, enemyEnergyGain))
        {
            if (player.GetHealth() > enemyDamage)
                player.SetHealth(player.GetHealth() - enemyDamage);
            else
                player.SetHealth(0);

            playerCombat.ForceNeutralOnHitStun();
            playerHitStunTimer = playerHitStunDuration;
            playerInvulnTimer = playerInvulnDuration;
            blinkAccum = 0.0f;
            drawPlayerVisible = false;

            if (enemyEnergy < maxEnergy)
            {
                enemyEnergy += enemyEnergyGain;
                if (enemyEnergy > maxEnergy)
                    enemyEnergy = maxEnergy;
            }
        }

        // Dibujar HUD principal con cronómetro central de 3 rondas
        bool playerHasWeapon = (player.GetWeapon1() != nullptr && playerWeaponTimer > 0.0f);
        int activePlayerSlot = (player.GetActualWeapon() == Weapon2) ? 2 : 1;

        FighterHUDState leftHud{
            "PLAYER",
            static_cast<float>(player.GetHealth()),
            static_cast<float>(playerMaxHealth),
            playerEnergy,
            maxEnergy,
            playerHasWeapon,
            activePlayerSlot,
            (playerHasWeapon && activePlayerSlot == 1) ? swordPickupIcon : Texture2D{},
            (playerHasWeapon && activePlayerSlot == 2) ? swordPickupIcon : Texture2D{},
            playerWeaponTimer};

        FighterHUDState rightHud{
            "ENEMY",
            enemy->GetHealth(),
            enemy->GetMaxHealth(),
            enemyEnergy,
            maxEnergy,
            enemy->HasWeapon(),
            1,
            enemy->HasWeapon() ? swordPickupIcon : Texture2D{},
            Texture2D{},
            enemy->GetWeaponTimer()};

        HUD::Draw(screenWidth, screenHeight, leftHud, rightHud, hudFont, currentRound, maxRounds, roundTimer);

        // Línea compacta de depuración para dificultad/acción/energía y controles
        const char *diffLabel =
            (currentDiff == Difficulty::EASY) ? "EASY" : (currentDiff == Difficulty::MEDIUM) ? "MEDIUM"
                                                                                             : "HARD";
        DrawText(TextFormat("Dif [1:EASY 2:MED 3:HARD]: %s | Accion CPU: %s | Energia: %.0f/%.0f%s",
                            diffLabel, ActionToString(enemy->GetCurrentAction()),
                            playerEnergy, maxEnergy, ultimateReady ? " [ULTIMATE LISTO]" : ""),
                 20, (int)(screenHeight * 0.18f), 18, YELLOW);
        DrawText("WASD: Mover | I: Punch | O: Backward | U: Thrust -> U: RotaryCut",
                 20, (int)(screenHeight * 0.18f) + 24, 16, LIGHTGRAY);
        DrawText("D,S,D+U: CrimsonOrbit | D,A,D+U: NeonBurst",
                 20, (int)(screenHeight * 0.18f) + 44, 16, LIGHTGRAY);

        EndDrawing();
    }

    if (swordPickupIcon.id != 0)
    {
        UnloadTexture(swordPickupIcon);
    }

    CloseWindow();
    return 0;
}