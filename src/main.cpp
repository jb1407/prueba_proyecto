#include <cstdlib>
#include <ctime>
#include <memory>
#include "raylib.h"
#include "CombatSystem.hpp"
#include "enemyAI.hpp"
#include "hitbox.hpp"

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

    void ClampPositionToScreen(Vector2 &pos, float width, float height, int screenWidth, int screenHeight)
    {
        if (pos.x < 0.0f)
            pos.x = 0.0f;
        if (pos.y < 0.0f)
            pos.y = 0.0f;
        if (pos.x > (float)screenWidth - width)
            pos.x = (float)screenWidth - width;
        if (pos.y > (float)screenHeight - height)
            pos.y = (float)screenHeight - height;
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

    Player player(100, 0, 100, 0, &neonSwordRed, nullptr, false, playerMoveBase);
    player.SetActualWeapon(Weapon1);

    Combat playerCombat(&player, 0, 0, false, 0.0f, false, 0);

    Difficulty currentDiff = Difficulty::MEDIUM;
    auto enemy = std::make_unique<EnemyAI>(enemyStartX, enemyStartY, assetManager, currentDiff);

    // Hurtbox del enemigo para recibir golpes del jugador
    Hitbox enemyHurtbox(enemy->GetPosition().x, enemy->GetPosition().y, 115.0f, 200.0f, true);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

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

        // Mantener offsets alineados cuando no se está en medio de un ataque con espada
        if (!player.GetIsAttack())
        {
            PlayerOffSet1 = PlayerPosition;
            PlayerOffSet2 = PlayerPosition;

        
        }

        Vector2 playerCenter = {
            PlayerPosition.x + 57.5f,
            PlayerPosition.y + 100.0f};

        BeginDrawing();
        ClearBackground((Color){110, 116, 130, 255});

        // Actualiza y dibuja el moveset NSR (con fallback automático a movimiento base)
        playerCombat.UpdateMoveNSRPlayer1();
        ClampPositionToScreen(PlayerPosition, 115.0f, 200.0f, screenWidth, screenHeight);

        if (!player.GetIsAttack())
        {
            PlayerOffSet1 = PlayerPosition;
            PlayerOffSet2 = PlayerPosition;
        }

        // Actualiza y dibuja al enemigo
        enemy->Update(playerCenter, player.GetIsAttack(), screenWidth, screenHeight);

        // 1. Actualizar hurtboxes
        playerCombat.UpdatePlayerHurtbox();

        bool isEnemyRetreating = (enemy->GetCurrentAction() == AIAction::RETREAT);
        float enemyHurtboxHeight = isEnemyRetreating ? 100.0f : 200.0f;
        float enemyHurtboxOffsetY = isEnemyRetreating ? 100.0f : 0.0f;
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

        DrawText(TextFormat("Dificultad [1: EASY | 2: MEDIUM | 3: HARD]: %s", diffLabel), 20, 20, 22, YELLOW);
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

    enemy.reset();
    CloseWindow();
    return 0;
}