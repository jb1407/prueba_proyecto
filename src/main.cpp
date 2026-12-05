#include <cstdlib>
#include <ctime>
#include <memory>
#include "raylib.h"
#include "CombatSystem.hpp"
#include "enemyAI.hpp"
#include "hitbox.hpp"

namespace
{
    enum class PickupType
    {
        SWORD,
        SPEAR
    };

    struct WeaponPickup
    {
        PickupType type = PickupType::SWORD;
        Vector2 position = {0.0f, 0.0f};
        float radius = 44.0f;
        bool active = true;
        Texture2D icon{};
    };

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

    Vector2 GetRandomPickupPosition(int screenWidth, int screenHeight, float radius, Vector2 avoidPos)
    {
        const float marginX = radius + 60.0f;
        const float minY = radius + 165.0f;
        const float maxY = (float)screenHeight - radius - 60.0f;

        Vector2 pos{0.0f, 0.0f};
        for (int i = 0; i < 15; ++i)
        {
            pos.x = (float)GetRandomValue((int)marginX, (int)((float)screenWidth - marginX));
            pos.y = (float)GetRandomValue((int)minY, (int)maxY);

            float dx = pos.x - avoidPos.x;
            float dy = pos.y - avoidPos.y;
            float minDist = radius + 90.0f;
            if ((dx * dx + dy * dy) >= (minDist * minDist))
            {
                break;
            }
        }
        return pos;
    }

    void DrawWeaponPickup(const WeaponPickup &pickup)
    {
        if (!pickup.active)
            return;

        DrawCircleV(pickup.position, pickup.radius, Fade(GOLD, 0.25f));
        DrawCircleLinesV(pickup.position, pickup.radius, GOLD);

        if (pickup.icon.id != 0)
        {
            float maxDimension = pickup.radius * 1.45f;
            float imgW = (float)pickup.icon.width;
            float imgH = (float)pickup.icon.height;
            float scale = maxDimension / ((imgW > imgH) ? imgW : imgH);

            float drawW = imgW * scale;
            float drawH = imgH * scale;

            Rectangle src{0.0f, 0.0f, imgW, imgH};
            Rectangle dst{pickup.position.x, pickup.position.y, drawW, drawH};
            Vector2 origin{drawW * 0.5f, drawH * 0.5f};

            DrawTexturePro(pickup.icon, src, dst, origin, -45.0f, WHITE);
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

    // 1. Cargar assets (capacidad amplia para evitar colisiones excesivas en la tabla hash)
    AssetManager assetManager(101);
    LoadAssetsToTable(assetManager);

    Texture2D swordPickupIcon = LoadTexture("assets/sprites/character/Weapons/NSR/NeonSwordRed.png");
    SetTextureFilter(swordPickupIcon, TEXTURE_FILTER_POINT);

    float playerStartX = screenWidth * 0.22f;
    float playerStartY = (screenHeight * 0.5f) - 100.0f;

    float enemyStartX = screenWidth * 0.68f;
    float enemyStartY = (screenHeight * 0.5f) - 100.0f;

    PlayerPosition = {playerStartX, playerStartY};
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    // 2. Construir MoveSets (base + Neon Sword Red con offsets del jugador)
    MoveSetData moveSetData;
    MoveSetBase playerMoveBase = moveSetData.CharacterMoveSetDefault(assetManager, &PlayerPosition);
    MoveSetWeapons nsrMoves = moveSetData.NeonSwordRedMoves(assetManager, &PlayerPosition, &PlayerOffSet1, &PlayerOffSet2);

    Weapon neonSwordRed("NeonSwordRed", nsrMoves, 0, true);

    // Jugador arranca sin arma equipada hasta recoger el pickup
    Player player(100, 0, 100, 0, nullptr, nullptr, false, playerMoveBase);
    player.SetActualWeapon(Weapon1);

    Combat playerCombat(&player, 0, 0, false, 0.0f, false, 0);

    // Pickup inicial de espada (por ahora enfocado en SWORD mientras llega la lanza)
    WeaponPickup weaponPickup;
    weaponPickup.type = PickupType::SWORD;
    weaponPickup.radius = 44.0f;
    weaponPickup.active = true;
    weaponPickup.icon = swordPickupIcon;
    weaponPickup.position = GetRandomPickupPosition(
        screenWidth,
        screenHeight,
        weaponPickup.radius,
        {PlayerPosition.x + 57.5f, PlayerPosition.y + 100.0f});

    // Reaparición tras recoger y temporizador de duración del arma equipada del jugador (15s)
    const float respawnDelay = 0.5f;
    const float equipDuration = 15.0f;
    float respawnTimer = 0.0f;
    float playerWeaponTimer = 0.0f;

    Difficulty currentDiff = Difficulty::MEDIUM;
    auto enemy = std::make_unique<EnemyAI>(enemyStartX, enemyStartY, assetManager, currentDiff);

    // Hurtbox del enemigo para recibir golpes del jugador y detectar pickups
    Hitbox enemyHurtbox(enemy->GetPosition().x, enemy->GetPosition().y, 115.0f, 200.0f, true);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        // Actualizar temporizador del arma equipada del jugador y retirarla al agotarse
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

        // Reaparecer pickup en otra posición cada vez que fue recogido
        if (!weaponPickup.active)
        {
            if (respawnTimer > 0.0f)
            {
                respawnTimer -= dt;
            }

            if (respawnTimer <= 0.0f)
            {
                respawnTimer = 0.0f;
                weaponPickup.position = GetRandomPickupPosition(
                    screenWidth,
                    screenHeight,
                    weaponPickup.radius,
                    playerCenter);
                weaponPickup.active = true;
            }
        }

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

        // Mantener offsets alineados cuando no se está ejecutando un ataque multicapa
        if (!player.GetIsAttack())
        {
            PlayerOffSet1 = PlayerPosition;
            PlayerOffSet2 = PlayerPosition;
            playerCombat.SetFlipX(enemy->GetPosition().x < PlayerPosition.x);
        }

        playerCenter = {
            PlayerPosition.x + 57.5f,
            PlayerPosition.y + 100.0f};

        BeginDrawing();
        ClearBackground((Color){110, 116, 130, 255});

        // Actualizar hurtboxes antes de revisar recogida del pickup
        playerCombat.UpdatePlayerHurtbox();

        bool isEnemyRetreating = (enemy->GetCurrentAction() == AIAction::RETREAT);
        float enemyHurtboxHeight = isEnemyRetreating ? 100.0f : 200.0f;
        float enemyHurtboxOffsetY = isEnemyRetreating ? 100.0f : 0.0f;
        enemyHurtbox = Hitbox(enemy->GetPosition().x, enemy->GetPosition().y + enemyHurtboxOffsetY, 115.0f, enemyHurtboxHeight, true);

        // Dibujar pickup en el campo y comprobar recogida (jugador o enemigo)
        DrawWeaponPickup(weaponPickup);

        if (weaponPickup.active)
        {
            bool pickedByPlayer = CheckCollisionCircleRec(weaponPickup.position, weaponPickup.radius, playerCombat.GetPlayerHurtbox().GetRect());
            bool pickedByEnemy = CheckCollisionCircleRec(weaponPickup.position, weaponPickup.radius, enemyHurtbox.GetRect());

            if (pickedByPlayer || pickedByEnemy)
            {
                weaponPickup.active = false;
                respawnTimer = respawnDelay;

                if (pickedByPlayer)
                {
                    player.SetWeapon1(&neonSwordRed);
                    player.SetActualWeapon(Weapon1);
                    playerWeaponTimer = equipDuration;
                }
                else
                {
                    enemy->EquipWeapon(equipDuration);
                }
            }
        }

        // Actualiza y dibuja el moveset NSR (con fallback automático a movimiento base)
        playerCombat.UpdateMoveNSRPlayer1();

        // Actualiza y dibuja al enemigo (evaluando si le conviene ir por el pickup)
        enemy->Update(playerCenter, player.GetIsAttack(), screenWidth, screenHeight,
                      weaponPickup.active, weaponPickup.position);

        // Refrescar hurtbox del enemigo tras su movimiento del frame
        playerCombat.UpdatePlayerHurtbox();
        isEnemyRetreating = (enemy->GetCurrentAction() == AIAction::RETREAT);
        enemyHurtboxHeight = isEnemyRetreating ? 100.0f : 200.0f;
        enemyHurtboxOffsetY = isEnemyRetreating ? 100.0f : 0.0f;
        enemyHurtbox = Hitbox(enemy->GetPosition().x, enemy->GetPosition().y + enemyHurtboxOffsetY, 115.0f, enemyHurtboxHeight, true);

        // 2. Actualizar hitboxes y daño del jugador desde CombatSystem
        playerCombat.UpdatePlayerHitboxes(dt, enemyHurtbox.GetRect(), [&](float dmg) {
            enemy->TakeDamage(dmg);
        });

        // 3. Hitbox y daño del ataque del enemigo (encapsulados en EnemyAI)
        enemy->UpdateAttackHitbox(playerCenter);
        int enemyDamage = 0;
        if (enemy->TryApplyAttackHit(playerCombat.GetPlayerHurtbox().GetRect(), enemyDamage))
        {
            if (player.GetHealth() > enemyDamage)
                player.SetHealth(player.GetHealth() - enemyDamage);
            else
                player.SetHealth(0);
        }

        // 4. Dibujar cajas para calibrar en pantalla
        playerCombat.GetPlayerHurtbox().Draw(GREEN);
        enemyHurtbox.Draw(SKYBLUE);
        playerCombat.GetPunchHitbox().Draw(RED);
        playerCombat.GetSwordHitbox().Draw(MAGENTA);
        enemy->DrawAttackHitbox(ORANGE);

        const char *diffLabel =
            (currentDiff == Difficulty::EASY) ? "EASY" : (currentDiff == Difficulty::MEDIUM) ? "MEDIUM"
                                                                                             : "HARD";
        const char *playerWeaponLabel = (player.GetWeapon1() != nullptr && playerWeaponTimer > 0.0f) ? "ARMADO" : "DESARMADO";
        const char *enemyWeaponLabel = enemy->HasWeapon() ? "ARMADO" : "DESARMADO";

        DrawText(TextFormat("Dif [1:EASY 2:MED 3:HARD]: %s | Jugador: %s (%.1fs) | CPU: %s (%.1fs)",
                            diffLabel, playerWeaponLabel, playerWeaponTimer, enemyWeaponLabel, enemy->GetWeaponTimer()),
                 20, 20, 20, YELLOW);
        DrawText(TextFormat("HP Jugador: %d | HP Enemigo: %.0f | Accion CPU: %s",
                            player.GetHealth(), enemy->GetHealth(), ActionToString(enemy->GetCurrentAction())),
                 20, 50, 20, RAYWHITE);
        DrawText(TextFormat("Jugador Pos: (%.0f, %.0f) | Enemigo Pos: (%.0f, %.0f)",
                            PlayerPosition.x, PlayerPosition.y,
                            enemy->GetPosition().x, enemy->GetPosition().y),
                 20, 76, 18, LIGHTGRAY);
        DrawText("WASD: Mover | I: Punch | O: Backward | U: Thrust -> U: RotaryCut", 20, 102, 18, LIGHTGRAY);
        DrawText("D,S,D+U: CrimsonOrbit | D,A,D+U: NeonBurst (invierte si miras izq)", 20, 125, 18, LIGHTGRAY);

        EndDrawing();
    }

    if (swordPickupIcon.id != 0)
    {
        UnloadTexture(swordPickupIcon);
    }

    CloseWindow();
    return 0;
}