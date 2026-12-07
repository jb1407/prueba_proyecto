#ifndef CombatSystem_HPP
#define CombatSystem_HPP

#include <functional>
#include "PlayerAndWeapons.hpp"
#include "hitbox.hpp"

class MoveSetData
{
private:
    std::vector<Move*> AllMoves;

public:
    MoveSetData();
    MoveSetData(const MoveSetData&) = delete;
    MoveSetData& operator=(const MoveSetData&) = delete;

    MoveSetBase CharacterMoveSetDefault(AssetManager&, Vector2*); // Está preparado para recibir tanto el vector del jugador como el del Bot
    MoveSetWeapons NeonSwordRedMoves(AssetManager&, Vector2*, Vector2*, Vector2*);

    ~MoveSetData();
};

class Combat // Las animaciones tienen múltiples propiedades. Las mismas así como la información de los inputs se manejarán aquí (uno por jugador)
{
private:
    Player* P; // Todos los datos del jugador

    int DepthSwapStart; // Propiedades clave de la animación al momento de ejecutarse
    int DepthSwapEnd;
    bool FlipX;
    float Rotation;

    int FrameCounterMove = 0; // Se maneja internamente

    bool MoveEndOrReset; // Maneja el finished o reseteo de la animación
    int FrameMoveEnd; // Indica en qué frame la animación debe terminar (en caso de ser cancelable)

    CombatManager PlayerCombat{nullptr, nullptr, CombatMode::UnArmed};

    bool IsBackward = false;
    Vector2 DashVelocity = {8, 8};

    // Hurtbox y hitboxes gestionadas por el sistema de combate del jugador
    Hitbox PlayerHurtbox{0.0f, 0.0f, 115.0f, 200.0f, true};
    Hitbox PunchHitbox{0.0f, 0.0f, 55.0f, 45.0f, false};
    Hitbox SwordHitbox{0.0f, 0.0f, 130.0f, 55.0f, false};

    float PunchActiveTimer = 0.0f;
    bool PunchHitApplied = false;

    Move* LastSwordMove = nullptr;
    bool SwordHitApplied = false;

public:
    Combat() = delete;
    Combat(const Combat&) = delete;
    Combat& operator=(const Combat&) = delete;

    Combat(Player*, int, int, bool, float, bool, int);

    void SetDepthSwapStart(int);
    void SetDepthSwapEnd(int);
    void SetMoveEnd(bool);
    void SetFrameMoveEnd(int);
    void SetFlipX(bool);
    void SetRotation(float);

    int GetDepthSwapStart() const;
    int GetDepthSwapEnd() const;
    bool GetMoveEnd() const;
    int GetFrameMoveEnd() const;
    bool GetFlipX() const;
    float GetRotation() const;

    int GetFrameCounterMove() const;
    bool GetIsBackward() const;
    const CombatManager& GetCombatManager() const;

    const Hitbox& GetPlayerHurtbox() const;
    const Hitbox& GetPunchHitbox() const;
    const Hitbox& GetSwordHitbox() const;

    void ForceNeutralOnHitStun();
    void RenderStunnedPose();

    void UpdatePlayerHurtbox();
    void UpdatePlayerHitboxes(float dt, const Rectangle& targetHurtboxRect, const std::function<void(float, float)>& onDealDamage);

    void DrawPlayer(bool drawStunned);
    void UpdateMoveBasePlayer1();
    void UpdateMoveNSRPlayer1();
};

#endif