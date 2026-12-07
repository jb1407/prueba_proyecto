#include "CombatSystem.hpp"
#include <cmath>
#include <deque>

MoveSetData::MoveSetData() {}

MoveSetBase MoveSetData::CharacterMoveSetDefault(AssetManager& AssetManager, Vector2* V1)
{
    Move* C_Standing = new Move("Standing", AssetManager.Search("C_Standing"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_Walk = new Move("Walk", AssetManager.Search("C_Walk"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_WalkUP = new Move("WalkUP", AssetManager.Search("C_WalkUP"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_WalkDown = new Move("WalkDown", AssetManager.Search("C_WalkDown"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_Punch = new Move("Punch", AssetManager.Search("C_Punch"), nullptr, nullptr, V1, nullptr, nullptr);
    Move* C_Backward = new Move("BackWard", AssetManager.Search("C_Backward"), nullptr, nullptr, V1, nullptr, nullptr);

    AllMoves.push_back(C_Standing);
    AllMoves.push_back(C_Walk);
    AllMoves.push_back(C_WalkUP);
    AllMoves.push_back(C_WalkDown);
    AllMoves.push_back(C_Punch);
    AllMoves.push_back(C_Backward);

    return MoveSetBase{C_Standing, C_Walk, C_WalkUP, C_WalkDown, C_Punch, C_Backward};
}

MoveSetWeapons MoveSetData::NeonSwordRedMoves(AssetManager& AssetManager, Vector2* V1, Vector2* V2, Vector2* V3)
{
    Move* Thrust = new Move("Thrust", AssetManager.Search("NSR_Normal1(Character)"), AssetManager.Search("NSR_Normal1(Sword)"), nullptr, V1, V2, nullptr);
    Move* RotaryCut = new Move("RotaryCut", AssetManager.Search("NSR_Normal2(Character)"), AssetManager.Search("NSR_Normal2(Sword)"), nullptr, V1, V2, nullptr);
    Move* CrimsonOrbit = new Move("CrimsonOrbit", AssetManager.Search("NSR_Special1(Character)"), AssetManager.Search("NSR_Special1(Sword)"), AssetManager.Search("NSR_Special1(Circle)"), V1, V2, V3);
    Move* NeonBurst = new Move("NeonBurst", AssetManager.Search("NSR_Special2(Character)"), AssetManager.Search("NSR_Special2(Sword)"), AssetManager.Search("NSR_Special2(Courteous)"), V1, V2, V3);
    Move* PiercedByLight = new Move("PiercedByLight", AssetManager.Search("NSR_Ultimate(Character)"), AssetManager.Search("NSR_Ultimate(Sword)"), nullptr, V1, V2, nullptr);

    Thrust->AddAllowedFollowUp("RotaryCut");
    RotaryCut->AddAllowedFollowUp("CrimsonOrbit");
    RotaryCut->AddAllowedFollowUp("NeonBurst");
    CrimsonOrbit->AddAllowedFollowUp("RotaryCut");
    NeonBurst->AddAllowedFollowUp("RotaryCut");

    AllMoves.push_back(Thrust);
    AllMoves.push_back(RotaryCut);
    AllMoves.push_back(CrimsonOrbit);
    AllMoves.push_back(NeonBurst);
    AllMoves.push_back(PiercedByLight);

    return MoveSetWeapons{Thrust, RotaryCut, CrimsonOrbit, NeonBurst, PiercedByLight};
}

MoveSetData::~MoveSetData()
{
    for (Move* movePtr : AllMoves)
    {
        delete movePtr;
    }
    AllMoves.clear();
}

Combat::Combat(Player* p, int depthSwapStart, int depthSwapEnd, bool flipX, float rotation, bool moveEndOrReset, int frameMoveEnd)
    : P(p),
      DepthSwapStart(depthSwapStart),
      DepthSwapEnd(depthSwapEnd),
      FlipX(flipX),
      Rotation(rotation),
      MoveEndOrReset(moveEndOrReset),
      FrameMoveEnd(frameMoveEnd)
{
    PlayerHurtbox = Hitbox(PlayerPosition.x, PlayerPosition.y, 115.0f, 200.0f, true);
}

void Combat::SetDepthSwapStart(int start) { DepthSwapStart = start; }
void Combat::SetDepthSwapEnd(int end) { DepthSwapEnd = end; }
void Combat::SetMoveEnd(bool finished) { MoveEndOrReset = finished; }
void Combat::SetFrameMoveEnd(int frameEnd) { FrameMoveEnd = frameEnd; }
void Combat::SetFlipX(bool flip) { FlipX = flip; }
void Combat::SetRotation(float rot) { Rotation = rot; }

int Combat::GetDepthSwapStart() const { return DepthSwapStart; }
int Combat::GetDepthSwapEnd() const { return DepthSwapEnd; }
bool Combat::GetMoveEnd() const { return MoveEndOrReset; }
int Combat::GetFrameMoveEnd() const { return FrameMoveEnd; }
bool Combat::GetFlipX() const { return FlipX; }
float Combat::GetRotation() const { return Rotation; }

int Combat::GetFrameCounterMove() const { return FrameCounterMove; }
bool Combat::GetIsBackward() const { return IsBackward; }
const CombatManager& Combat::GetCombatManager() const { return PlayerCombat; }

const Hitbox& Combat::GetPlayerHurtbox() const { return PlayerHurtbox; }
const Hitbox& Combat::GetPunchHitbox() const { return PunchHitbox; }
const Hitbox& Combat::GetSwordHitbox() const { return SwordHitbox; }

void Combat::ForceNeutralOnHitStun()
{
    if (P == nullptr) return;

    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    PlayerCombat.SetPrevMove(nullptr);
    PlayerCombat.SetCurrentMove(nullptr);

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    IsBackward = false;
    PunchActiveTimer = 0.0f;
    PunchHitApplied = false;
    PunchHitbox.SetActive(false);

    LastSwordMove = nullptr;
    SwordHitApplied = false;
    SwordHitbox.SetActive(false);

    P->SetIsAttack(false);
}

void Combat::RenderStunnedPose()
{
    if (P == nullptr) return;

    Move* standing = P->GetMoveBase().Standing;
    if (standing == nullptr) return;

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    PlayerOffSet1 = PlayerPosition;
    PlayerOffSet2 = PlayerPosition;

    PlayerCombat.SetCurrentMove(standing);
    if (!PlayerCombat.ValidateMove()) return;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
}

void Combat::UpdatePlayerHurtbox()
{
    float hurtboxHeight = IsBackward ? 100.0f : 200.0f;
    float hurtboxOffsetY = IsBackward ? 100.0f : 0.0f;
    PlayerHurtbox = Hitbox(PlayerPosition.x, PlayerPosition.y + hurtboxOffsetY, 115.0f, hurtboxHeight, true);
}

void Combat::UpdatePlayerHitboxes(float dt, const Rectangle& targetHurtboxRect, const std::function<void(float, float)>& onDealDamage)
{
    if (P == nullptr) return;

    // 1. Punch ligado al frame de animación (daño: 1, energía: +1)
    Move* currentMove = PlayerCombat.GetCurrentMove();
    Move* basePunch = P->GetMoveBase().Punch;
    int animFrame1 = PlayerCombat.GetAnimState().CurrentFrame1;

    if (currentMove != basePunch && !P->GetIsAttack())
    {
        PunchActiveTimer = 0.0f;
        PunchHitApplied = false;
        PunchHitbox.SetActive(false);
    }

    if (IsKeyPressed(KEY_I) && (currentMove == nullptr || currentMove == basePunch))
    {
        PunchActiveTimer = 0.14f;
        PunchHitApplied = false;
    }

    if (PunchActiveTimer > 0.0f)
    {
        PunchActiveTimer -= dt;
        if (PunchActiveTimer < 0.0f)
            PunchActiveTimer = 0.0f;
    }

    bool punchWindowActive = false;
    if (P->GetIsAttack() && currentMove == basePunch && basePunch != nullptr && basePunch->GetAnimation1() != nullptr)
    {
        punchWindowActive = (animFrame1 >= 2 && animFrame1 <= 3);
    }
    else
    {
        punchWindowActive = (PunchActiveTimer > 0.03f && PunchActiveTimer < 0.09f);
    }

    PunchHitbox.SetActive(punchWindowActive);
    if (punchWindowActive)
    {
        float hitX = FlipX
                         ? (PlayerPosition.x - PunchHitbox.GetRect().width - 5.0f)
                         : (PlayerPosition.x + 115.0f + 5.0f);
        float hitY = PlayerPosition.y + 100.0f;
        PunchHitbox.UpdatePosition(hitX, hitY, 0.0f, 0.0f);

        if (!PunchHitApplied && PunchHitbox.CheckCollision(targetHurtboxRect))
        {
            if (onDealDamage) onDealDamage(1.0f, 1.0f);
            PunchHitApplied = true;
        }
    }
    else if (PunchActiveTimer == 0.0f && (!P->GetIsAttack() || currentMove != basePunch))
    {
        PunchHitApplied = false;
    }

    // 2. Hitbox de espada NeonSwordRed (ventanas ajustadas a CurrentFrame1)
    Weapon* activeWeapon = (P->GetActualWeapon() == Weapon1) ? P->GetWeapon1() : P->GetWeapon2();
    Move* activeMove = PlayerCombat.GetCurrentMove();

    if (activeMove != LastSwordMove)
    {
        LastSwordMove = activeMove;
        SwordHitApplied = false;
    }

    bool swordWindowActive = false;
    bool centerOnPlayer = false;
    float swordW = 130.0f;
    float swordH = 55.0f;
    float swordOffsetY = 55.0f;
    float swordGapX = 5.0f;
    float swordDamage = 3.0f;
    float swordEnergyGain = 2.0f;

    if (P->GetIsAttack() && activeWeapon != nullptr && activeMove != nullptr)
    {
        MoveSetWeapons nsrMoves = activeWeapon->GetMoveSet();

        if (activeMove == nsrMoves.Normal1)
        { // Thrust (daño: 3, energía: +2)
            swordW = 200.0f;
            swordH = 35.0f;
            swordOffsetY = 120.0f;
            swordGapX = 5.0f;
            swordDamage = 3.0f;
            swordEnergyGain = 2.0f;
            swordWindowActive = (animFrame1 >= 2 && animFrame1 <= 4);
        }
        else if (activeMove == nsrMoves.Normal2)
        { // RotaryCut (daño: 5, energía: +2)
            swordDamage = 5.0f;
            swordEnergyGain = 2.0f;

            if (animFrame1 >= 1 && animFrame1 <= 2)
            {
                swordW = 140.0f;
                swordH = 120.0f;
                swordOffsetY = 10.0f;
                swordGapX = -15.0f;
                swordWindowActive = true;
            }
            else if (animFrame1 >= 3 && animFrame1 <= 4)
            {
                swordW = 200.0f;
                swordH = 200.0f;
                swordOffsetY = 0.0f;
                swordGapX = 10.0f;
                swordWindowActive = true;
            }
            else if (animFrame1 >= 5 && animFrame1 <= 6)
            {
                swordW = 140.0f;
                swordH = 140.0f;
                swordOffsetY = 55.0f;
                swordGapX = 0.0f;
                swordWindowActive = true;
            }
        }
        else if (activeMove == nsrMoves.Special1)
        { // CrimsonOrbit (daño: 7, energía: +3)
            centerOnPlayer = true;
            swordW = 240.0f;
            swordH = 220.0f;
            swordDamage = 7.0f;
            swordEnergyGain = 3.0f;
            swordWindowActive = (animFrame1 >= 4 && animFrame1 <= 8);
        }
        else if (activeMove == nsrMoves.Special2)
        { // NeonBurst (daño: 7, energía: +3)
            centerOnPlayer = true;
            swordW = 240.0f;
            swordH = 220.0f;
            swordDamage = 7.0f;
            swordEnergyGain = 3.0f;
            swordWindowActive = (animFrame1 >= 4 && animFrame1 <= 8);
        }
        else if (activeMove == nsrMoves.Ultimate)
        { // PiercedByLight (daño: 50, energía: +0)
            swordW = 240.0f;
            swordH = 90.0f;
            swordOffsetY = 55.0f;
            swordGapX = 0.0f;
            swordDamage = 50.0f;
            swordEnergyGain = 0.0f;
            swordWindowActive = (animFrame1 >= 4 && animFrame1 <= 8);
        }
    }
    else
    {
        SwordHitbox.SetActive(false);
        SwordHitApplied = false;
    }

    if (swordWindowActive)
    {
        float sHitX = 0.0f;
        float sHitY = 0.0f;

        if (centerOnPlayer)
        {
            sHitX = (PlayerPosition.x + 57.5f) - (swordW * 0.5f);
            sHitY = (PlayerPosition.y + 100.0f) - (swordH * 0.5f);
        }
        else
        {
            sHitX = FlipX
                              ? (PlayerPosition.x - swordW - swordGapX)
                              : (PlayerPosition.x + 115.0f + swordGapX);
            sHitY = PlayerPosition.y + swordOffsetY;
        }

        SwordHitbox = Hitbox(sHitX, sHitY, swordW, swordH, true);

        if (!SwordHitApplied && SwordHitbox.CheckCollision(targetHurtboxRect))
        {
            if (onDealDamage) onDealDamage(swordDamage, swordEnergyGain);
            SwordHitApplied = true;
        }
    }
    else
    {
        SwordHitbox.SetActive(false);
    }
}

void Combat::DrawPlayer(bool drawStunned)
{
    if (P == nullptr) return;

    if (drawStunned)
    {
        Move* standing = P->GetMoveBase().Standing;
        if (standing == nullptr) return;
        PlayerCombat.SetCurrentMove(standing);
        if (!PlayerCombat.ValidateMove()) return;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, false, true);
        return;
    }

    if (PlayerCombat.ValidateMove())
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, false, true);
    }
}

void Combat::UpdateMoveBasePlayer1()
{
    MoveSetBase base = P->GetMoveBase();
    Move* current = PlayerCombat.GetCurrentMove();

    const bool moveLeft  = IsKeyDown(KEY_A);
    const bool moveRight = IsKeyDown(KEY_D);
    const bool moveUp    = IsKeyDown(KEY_W);
    const bool moveDown  = IsKeyDown(KEY_S);

    // 1. Estados activos de acción / retroceso (Punch o BackWard)
    if (P->GetIsAttack() || IsBackward)
    {
        if (current == base.Punch)
        {
            if (PlayerCombat.GetAnimState().CurrentFrame1 == base.Punch->GetAnimation1()->totalFrames - 1)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                IsBackward = false;
                P->SetIsAttack(false);
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }

        if (current == base.BackWard)
        {
            const bool hasHorizontal = (moveLeft != moveRight);
            const bool hasVertical   = (moveUp != moveDown);

            float vx = 0.0f;
            float vy = 0.0f;

            if (hasHorizontal)
            {
                vx = moveLeft ? -DashVelocity.x : DashVelocity.x;
            }
            else if (!hasVertical)
            {
                // Retroceso por defecto cuando no hay teclas direccionales
                vx = FlipX ? DashVelocity.x : -DashVelocity.x;
            }

            if (hasVertical)
            {
                vy = moveUp ? -DashVelocity.y : DashVelocity.y;
            }

            if (vx != 0.0f && vy != 0.0f)
            {
                const float invSqrt2 = 0.70710678f;
                vx *= invSqrt2;
                vy *= invSqrt2;
            }

            // Solo acelera y alarga este retroceso del jugador
            const float backwardSpeedScale = 2.2f;
            PlayerPosition.x += vx * backwardSpeedScale;
            PlayerPosition.y += vy * backwardSpeedScale;

            if (PlayerCombat.GetAnimState().CurrentFrame1 == base.BackWard->GetAnimation1()->totalFrames - 1)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                IsBackward = false;
                P->SetIsAttack(false);
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }
    }

    // 2. Disparadores de nuevas acciones (Punch con I / BackWard con O)
    if (IsKeyPressed(KEY_I))
    {
        if (current != base.Punch)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }

        PlayerCombat.SetCurrentMove(base.Punch);
        if (!PlayerCombat.ValidateMove()) return;

        if (moveLeft)       FlipX = true;
        else if (moveRight) FlipX = false;

        P->SetIsAttack(true);
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        return;
    }

    if (IsKeyPressed(KEY_O))
    {
        if (current != base.BackWard)
        {
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        }

        PlayerCombat.SetCurrentMove(base.BackWard);
        if (!PlayerCombat.ValidateMove()) return;

        IsBackward = true;
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        return;
    }

    // 3. Movimiento base (recto y diagonal) o estado neutro (Standing)
    Move* nextMove = base.Standing;
    float dx = 0.0f;
    float dy = 0.0f;

    if (moveLeft)  dx -= (float)GetScreenWidth() / 150.0f;
    if (moveRight) dx += (float)GetScreenWidth() / 150.0f;
    if (moveUp)    dy -= (float)GetScreenHeight() / 80.0f;
    if (moveDown)  dy += (float)GetScreenHeight() / 80.0f;

    const bool hasHorizontal = (moveLeft != moveRight);
    const bool hasVertical   = (moveUp != moveDown);

    if (hasHorizontal)
    {
        FlipX = moveLeft;
        nextMove = base.Walk;
    }
    else if (hasVertical)
    {
        nextMove = moveUp ? base.WalkUP : base.WalkDown;
    }

    if (dx != 0.0f && dy != 0.0f)
    {
        const float invSqrt2 = 0.70710678f;
        dx *= invSqrt2;
        dy *= invSqrt2;
    }

    if (current != nextMove)
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    }

    PlayerCombat.SetCurrentMove(nextMove);
    if (!PlayerCombat.ValidateMove()) return;

    if (PlayerCombat.GetAnimState().CurrentFrame1 == nextMove->GetAnimation1()->totalFrames - 1)
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    }

    PlayerPosition.x += dx;
    PlayerPosition.y += dy;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
}

// Neon Sword Red Moves
void Combat::UpdateMoveNSRPlayer1()
{
    struct DirStep
    {
        int dir;        // 1 = Forward, 2 = Backward, 3 = Down, 4 = Up
        float time;
    };

    static std::deque<DirStep> dirBuffer;
    static Move* bufferedNext = nullptr;
    static int specialCount = 0;
    static const float bufferWindow = 0.50f;
    static const int cancelPercent = 60;

    Weapon* activeWeapon = (P->GetActualWeapon() == Weapon1) ? P->GetWeapon1() : P->GetWeapon2();
    if (activeWeapon == nullptr)
    {
        UpdateMoveBasePlayer1();
        return;
    }

    if (IsBackward)
    {
        UpdateMoveBasePlayer1();
        return;
    }

    MoveSetWeapons nsr = activeWeapon->GetMoveSet();
    Move* current = PlayerCombat.GetCurrentMove();
    float now = (float)GetTime();

    const bool moveLeft  = IsKeyDown(KEY_A);
    const bool moveRight = IsKeyDown(KEY_D);

    while (!dirBuffer.empty() && (now - dirBuffer.front().time) > bufferWindow)
    {
        dirBuffer.pop_front();
    }

    KeyboardKey fwdKey  = FlipX ? KEY_A : KEY_D;
    KeyboardKey backKey = FlipX ? KEY_D : KEY_A;

    if (IsKeyPressed(fwdKey))  dirBuffer.push_back({1, now});
    if (IsKeyPressed(backKey)) dirBuffer.push_back({2, now});
    if (IsKeyPressed(KEY_S))   dirBuffer.push_back({3, now});
    if (IsKeyPressed(KEY_W))   dirBuffer.push_back({4, now});

    while (dirBuffer.size() > 8) dirBuffer.pop_front();

    auto hasSequence = [&](int a, int b, int c) -> bool {
        int step = 0;
        for (const auto& item : dirBuffer)
        {
            if ((now - item.time) > bufferWindow) continue;
            if (step == 0 && item.dir == a)      step = 1;
            else if (step == 1 && item.dir == b) step = 2;
            else if (step == 2 && item.dir == c) return true;
        }
        return false;
    };

    auto isSpecial = [&](Move* mv) -> bool {
        return (mv != nullptr) && (mv == nsr.Special1 || mv == nsr.Special2);
    };

    // =========================================================================
    // ZONA DE CONFIGURACIÓN POR MOVIMIENTO (Profundidad y Offsets de capas)
    // =========================================================================
    auto configureMoveVisuals = [&](Move* mv, bool flip) {
        float dirSign = flip ? -1.0f : 1.0f;

        DepthSwapStart = 0;
        DepthSwapEnd   = 0;
        PlayerOffSet1  = PlayerPosition;
        PlayerOffSet2  = PlayerPosition;

        auto applyLayerOffset = [&](Vector2& layerPos, float baseX, float baseY, float flipXOff, float flipYOff) {
            layerPos.x = PlayerPosition.x + (baseX * dirSign) + (flip ? flipXOff : 0.0f);
            layerPos.y = PlayerPosition.y + baseY + (flip ? flipYOff : 0.0f);
        };

        if (mv == nsr.Normal1) // --- THRUST ---
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(PlayerOffSet1, 5.0f, 125.0f, -280.0f, 0.0f);
        }
        else if (mv == nsr.Normal2) // --- ROTARY CUT ---
        {
            DepthSwapStart = 5;
            DepthSwapEnd   = 12;
            applyLayerOffset(PlayerOffSet1, -160.0f, -90.0f, -350.0f, -10.0f);
        }
        else if (mv == nsr.Special1) // --- CRIMSON ORBIT ---
        {
            DepthSwapStart = 4;
            DepthSwapEnd   = 14;
            applyLayerOffset(PlayerOffSet1, 0.0f, 0.0f, 0.0f, 0.0f);
            applyLayerOffset(PlayerOffSet2, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        else if (mv == nsr.Special2) // --- NEON BURST ---
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(PlayerOffSet1, 0.0f, 0.0f, 0.0f, 0.0f);
            applyLayerOffset(PlayerOffSet2, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        else if (mv == nsr.Ultimate) // --- PIERCED BY LIGHT ---
        {
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            applyLayerOffset(PlayerOffSet1, 0.0f, 0.0f, 0.0f, 0.0f);
        }
    };

    auto resolveMove = [&](Move* curr) -> Move* {
        if (hasSequence(1, 3, 1)) return nsr.Special1;
        if (hasSequence(1, 2, 1)) return nsr.Special2;

        if (P->GetIsAttack() && (curr == nsr.Normal1 || isSpecial(curr)))
        {
            return nsr.Normal2;
        }

        return nsr.Normal1;
    };

    auto startMove = [&](Move* next) {
        if (next == nullptr) return;

        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);

        if (moveLeft && !moveRight)      FlipX = true;
        else if (moveRight && !moveLeft) FlipX = false;

        configureMoveVisuals(next, FlipX);

        if (isSpecial(next))
        {
            specialCount++;
        }

        SwordHitApplied = false;
        PlayerCombat.SetPrevMove(PlayerCombat.GetCurrentMove());
        PlayerCombat.SetCurrentMove(next);
        if (!PlayerCombat.ValidateMove()) return;

        P->SetIsAttack(true);
        bufferedNext = nullptr;
        dirBuffer.clear();
    };

    auto animFinished = [&](Move* mv, const AnimationState& st) -> bool {
        if (mv == nullptr) return true;
        bool f1 = (mv->GetAnimation1() == nullptr) || (st.CurrentFrame1 >= mv->GetAnimation1()->totalFrames - 1);
        bool f2 = (mv->GetAnimation2() == nullptr) || (st.CurrentFrame2 >= mv->GetAnimation2()->totalFrames - 1);
        bool f3 = (mv->GetAnimation3() == nullptr) || (st.CurrentFrame3 >= mv->GetAnimation3()->totalFrames - 1);
        return f1 && f2 && f3;
    };

    if (P->GetIsAttack() && current != nullptr)
    {
        AnimationState state = PlayerCombat.GetAnimState();

        if (IsKeyPressed(KEY_U) && bufferedNext == nullptr && specialCount < 2)
        {
            Move* candidate = resolveMove(current);
            if (candidate != nullptr && current->CanChainInto(candidate->GetAtName()))
            {
                bufferedNext = candidate;
            }
        }

        int total1 = current->GetAnimation1() ? current->GetAnimation1()->totalFrames : 1;
        int cancelFrame = (total1 * cancelPercent) / 100;

        // Solo encadena si el golpe actual de espada conectó (SwordHitApplied == true)
        if (bufferedNext != nullptr && SwordHitApplied && state.CurrentFrame1 >= cancelFrame)
        {
            startMove(bufferedNext);
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }

        if (animFinished(current, state))
        {
            if (bufferedNext != nullptr && SwordHitApplied)
            {
                startMove(bufferedNext);
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
            PlayerCombat.SetPrevMove(nullptr);
            PlayerCombat.SetCurrentMove(nullptr);
            DepthSwapStart = 0;
            DepthSwapEnd   = 0;
            PlayerOffSet1  = PlayerPosition;
            PlayerOffSet2  = PlayerPosition;
            bufferedNext   = nullptr;
            specialCount   = 0;
            SwordHitApplied = false;
            P->SetIsAttack(false);
            return;
        }

        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        return;
    }

    if (IsKeyPressed(KEY_U))
    {
        specialCount = 0;
        SwordHitApplied = false;
        Move* initial = resolveMove(nullptr);
        if (initial == nsr.Normal1)
        {
            startMove(initial);
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }
    }

    UpdateMoveBasePlayer1();
}