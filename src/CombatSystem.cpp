#include "CombatSystem.hpp"
#include <cmath>
#include <deque>
#include <string>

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

MoveSetWeapons MoveSetData::PlasmaPiercerMoves(AssetManager& AssetManager, Vector2* V1, Vector2* V2, Vector2* V3)
{
    (void)V3;

    Move* PP_Normal1 = new Move("PP_Normal1", AssetManager.Search("PP_Normal1(Character)"), AssetManager.Search("PP_Normal1(PP)"), nullptr, V1, V2, nullptr);
    Move* PP_Normal2 = new Move("PP_Normal2", AssetManager.Search("PP_Normal2(Character)"), AssetManager.Search("PP_Normal2(PP)"), nullptr, V1, V2, nullptr);
    Move* PP_Special1 = new Move("PP_Special1", AssetManager.Search("PP_Special1(Character)"), AssetManager.Search("PP_Special1(PP)"), nullptr, V1, V2, nullptr);

    PP_Normal1->AddAllowedFollowUp("PP_Normal2");
    PP_Normal2->AddAllowedFollowUp("PP_Special1");
    PP_Special1->AddAllowedFollowUp("PP_Normal2");

    AllMoves.push_back(PP_Normal1);
    AllMoves.push_back(PP_Normal2);
    AllMoves.push_back(PP_Special1);

    return MoveSetWeapons{PP_Normal1, PP_Normal2, PP_Special1, nullptr, nullptr};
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
    PlayerHurtbox = Hitbox(PosPtr->x, PosPtr->y, 115.0f, 200.0f, true);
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
bool Combat::GetSwordHitApplied() const { return SwordHitApplied; }

int Combat::GetFrameCounterMove() const { return FrameCounterMove; }
bool Combat::GetIsBackward() const { return IsBackward; }
const CombatManager& Combat::GetCombatManager() const { return PlayerCombat; }

const Hitbox& Combat::GetPlayerHurtbox() const { return PlayerHurtbox; }
const Hitbox& Combat::GetPunchHitbox() const { return PunchHitbox; }
const Hitbox& Combat::GetSwordHitbox() const { return SwordHitbox; }

void Combat::SetPositionPointers(Vector2* pos, Vector2* off1, Vector2* off2)
{
    PosPtr = (pos != nullptr) ? pos : &PlayerPosition;
    OffSet1Ptr = (off1 != nullptr) ? off1 : PosPtr;
    OffSet2Ptr = (off2 != nullptr) ? off2 : PosPtr;
    PlayerHurtbox = Hitbox(PosPtr->x, PosPtr->y, 115.0f, 200.0f, true);
}

void Combat::SetControls(const CombatControls& controls)
{
    Controls = controls;
}

void Combat::ForceNeutralOnHitStun()
{
    if (P == nullptr) return;

    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
    PlayerCombat.SetPrevMove(nullptr);
    PlayerCombat.SetCurrentMove(nullptr);

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    *OffSet1Ptr = *PosPtr;
    *OffSet2Ptr = *PosPtr;

    IsBackward = false;
    PunchActiveTimer = 0.0f;
    PunchHitApplied = false;
    PunchHitbox.SetActive(false);

    LastSwordMove = nullptr;
    SwordHitApplied = false;
    SwordHitbox.SetActive(false);

    DirBuffer.clear();
    BufferedNext = nullptr;
    SpecialCount = 0;

    P->SetIsAttack(false);
}

void Combat::RenderStunnedPose()
{
    if (P == nullptr) return;

    Move* standing = P->GetMoveBase().Standing;
    if (standing == nullptr) return;

    DepthSwapStart = 0;
    DepthSwapEnd = 0;
    *OffSet1Ptr = *PosPtr;
    *OffSet2Ptr = *PosPtr;

    PlayerCombat.SetCurrentMove(standing);
    if (!PlayerCombat.ValidateMove()) return;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
}

void Combat::UpdatePlayerHurtbox()
{
    float hurtboxHeight = IsBackward ? 100.0f : 200.0f;
    float hurtboxOffsetY = IsBackward ? 100.0f : 0.0f;
    PlayerHurtbox = Hitbox(PosPtr->x, PosPtr->y + hurtboxOffsetY, 115.0f, hurtboxHeight, true);
}

void Combat::UpdatePlayerHitboxes(float dt, const Rectangle& targetHurtboxRect, const std::function<void(float, float)>& onDealDamage)
{
    (void)dt;
    if (P == nullptr) return;

    Move* currentMove = PlayerCombat.GetCurrentMove();
    Move* basePunch = P->GetMoveBase().Punch;
    int animFrame1 = PlayerCombat.GetAnimState().CurrentFrame1;

    bool punchWindowActive = (P->GetIsAttack()
                              && currentMove == basePunch
                              && basePunch != nullptr
                              && basePunch->GetAnimation1() != nullptr
                              && animFrame1 >= 2
                              && animFrame1 <= 3);

    PunchHitbox.SetActive(punchWindowActive);
    if (punchWindowActive)
    {
        float punchW = 55.0f;
        float punchH = 45.0f;

        // Ambos valores positivos mueven la cajita hacia la derecha (+X)
        float rightPunchShiftX = 20.0f; // Ajuste extra a la derecha cuando mira a la derecha (FlipX == false)
        float leftPunchShiftX  = 20.0f; // Ajuste extra a la derecha cuando mira a la izquierda (FlipX == true)
        float punchOffsetY     = 100.0f;

        float hitX = FlipX
                         ? (PosPtr->x - punchW - 5.0f + leftPunchShiftX)
                         : (PosPtr->x + 115.0f + 5.0f + rightPunchShiftX);
        float hitY = PosPtr->y + punchOffsetY;

        PunchHitbox = Hitbox(hitX, hitY, punchW, punchH, true);

        if (!PunchHitApplied && PunchHitbox.CheckCollision(targetHurtboxRect))
        {
            if (onDealDamage) onDealDamage(1.0f, 1.0f);
            PunchHitApplied = true;
        }
    }
    else
    {
        PunchActiveTimer = 0.0f;
        PunchHitApplied = false;
    }

    Weapon* activeWeapon = (P->GetActualWeapon() == Weapon1) ? P->GetWeapon1() : P->GetWeapon2();
    Move* activeMove = PlayerCombat.GetCurrentMove();

    if (activeMove != LastSwordMove)
    {
        LastSwordMove = activeMove;
        SwordHitApplied = false;
    }

    bool swordWindowActive = false;
    bool centerOnPlayer = false;
    bool isSwordNormal1Box = false;
    float swordW = 200.0f;
    float swordH = 55.0f;
    float swordOffsetY = 55.0f;
    float swordGapX = 5.0f;
    float swordDamage = 3.0f;
    float swordEnergyGain = 2.0f;

    const bool isPlasmaPiercer = (activeWeapon != nullptr && activeWeapon->GetWeaponName() == "PlasmaPiercer");

    if (P->GetIsAttack() && activeWeapon != nullptr && activeMove != nullptr)
    {
        MoveSetWeapons nsrMoves = activeWeapon->GetMoveSet();

        if (activeMove == nsrMoves.Normal1)
        {
            swordDamage = 3.0f;
            swordEnergyGain = 2.0f;

            if (isPlasmaPiercer)
            {
                bool firstThrustWindow  = (animFrame1 >= 5 && animFrame1 < 6);
                bool secondThrustWindow = (animFrame1 >= 18 && animFrame1 < 19);

                // Rastrea la fase para reiniciar SwordHitApplied al llegar a la segunda estocada
                static int lastSpearThrustPhase = 0; // 0: fuera/giro, 1: 1ra estocada, 2: 2da estocada
                int currentPhase = firstThrustWindow ? 1 : (secondThrustWindow ? 2 : 0);

                if (currentPhase != lastSpearThrustPhase)
                {
                    if (currentPhase == 2)
                    {
                        SwordHitApplied = false;
                    }
                    lastSpearThrustPhase = currentPhase;
                }

                swordWindowActive = firstThrustWindow || secondThrustWindow;
                swordW = 55.0f;
                swordH = 32.0f;
                swordOffsetY = 120.0f;
                swordGapX = 5.0f;
            }
            else
            {
                swordWindowActive = (animFrame1 >= 2 && animFrame1 <= 4);
                // Barra completa de la espada para Normal1 con desplazamiento simétrico por lado
                isSwordNormal1Box = true;
                swordW = 200.0f;
                swordH = 32.0f;
            }
        }
        else if (activeMove == nsrMoves.Normal2)
        {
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
        {
            centerOnPlayer = true;
            swordW = 240.0f;
            swordH = 220.0f;
            swordDamage = 7.0f;
            swordEnergyGain = 3.0f;
            swordWindowActive = (animFrame1 >= 4 && animFrame1 <= 8);
        }
        else if (activeMove == nsrMoves.Special2)
        {
            centerOnPlayer = true;
            swordW = 240.0f;
            swordH = 220.0f;
            swordDamage = 7.0f;
            swordEnergyGain = 3.0f;
            swordWindowActive = (animFrame1 >= 4 && animFrame1 <= 8);
        }
        else if (activeMove == nsrMoves.Ultimate)
        {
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

        if (isPlasmaPiercer)
        {
            swordW = 55.0f;
            swordH = 45.0f;

            // Ajustes del cuadradito de 55x45 para la punta de la lanza
            float rightSpearShiftX = 110.0f;   // +X mueve más a la derecha al mirar a la derecha (FlipX == false)
            float leftSpearShiftX  = 0.0f;     // +X mueve más a la derecha al mirar a la izquierda (FlipX == true)
            float spearOffsetY     = 140.0f;   // Altura en Y desde PosPtr->y

            sHitX = FlipX
                        ? (PosPtr->x - swordW - 5.0f + leftSpearShiftX)
                        : (PosPtr->x + 115.0f + 5.0f + rightSpearShiftX);
            sHitY = PosPtr->y + spearOffsetY;
        }
        else if (isSwordNormal1Box)
        {
            // Barra completa (200x32) para Normal1 de la espada:
            // Al mirar a la derecha (FlipX == false), shift negativo (-55) la corre hacia la izquierda para no pasarse.
            // Al mirar a la izquierda (FlipX == true), shift positivo (+55) la corre hacia la derecha para alinear con la hoja.
            float rightSwordShiftX  = 0.0f;
            float rightSwordOffsetY = 120.0f;

            float leftSwordShiftX   = 0.0f;
            float leftSwordOffsetY  = 120.0f;

            sHitX = FlipX
                        ? (PosPtr->x - swordW - 5.0f + leftSwordShiftX)
                        : (PosPtr->x + 115.0f + 5.0f + rightSwordShiftX);
            sHitY = FlipX
                        ? (PosPtr->y + leftSwordOffsetY)
                        : (PosPtr->y + rightSwordOffsetY);
        }
        else if (centerOnPlayer)
        {
            sHitX = (PosPtr->x + 57.5f) - (swordW * 0.5f);
            sHitY = (PosPtr->y + 100.0f) - (swordH * 0.5f);
        }
        else
        {
            sHitX = FlipX
                        ? (PosPtr->x - swordW - swordGapX)
                        : (PosPtr->x + 115.0f + swordGapX);
            sHitY = PosPtr->y + swordOffsetY;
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

    const bool moveLeft  = IsKeyDown(Controls.left);
    const bool moveRight = IsKeyDown(Controls.right);
    const bool moveUp    = IsKeyDown(Controls.up);
    const bool moveDown  = IsKeyDown(Controls.down);

    // Evita que P->GetIsAttack() quede colgado si ya no está ejecutando Punch ni BackWard
    if (P->GetIsAttack() && current != base.Punch && current != base.BackWard)
    {
        P->SetIsAttack(false);
        PunchActiveTimer = 0.0f;
        PunchHitApplied = false;
        PunchHitbox.SetActive(false);
    }

    if (P->GetIsAttack() || IsBackward)
    {
        if (current == base.Punch)
        {
            if (PlayerCombat.GetAnimState().CurrentFrame1 >= base.Punch->GetAnimation1()->totalFrames - 1)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                IsBackward = false;
                P->SetIsAttack(false);
                PunchActiveTimer = 0.0f;
                PunchHitApplied = false;
                PunchHitbox.SetActive(false);
                return;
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

            const float backwardSpeedScale = 2.2f;
            PosPtr->x += vx * backwardSpeedScale;
            PosPtr->y += vy * backwardSpeedScale;

            if (PlayerCombat.GetAnimState().CurrentFrame1 >= base.BackWard->GetAnimation1()->totalFrames - 1)
            {
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
                IsBackward = false;
                P->SetIsAttack(false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }
    }

    if (IsKeyPressed(Controls.punch))
    {
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
        PlayerCombat.SetCurrentMove(base.Punch);
        if (!PlayerCombat.ValidateMove()) return;

        if (moveLeft && !moveRight)      FlipX = true;
        else if (moveRight && !moveLeft) FlipX = false;

        PunchActiveTimer = 0.0f;
        PunchHitApplied = false;
        PunchHitbox.SetActive(false);

        P->SetIsAttack(true);
        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        return;
    }

    if (IsKeyPressed(Controls.backward))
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

    PosPtr->x += dx;
    PosPtr->y += dy;
    PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
}

void Combat::UpdateMoveNSRPlayer1()
{
    static const float bufferWindow = 0.85f;
    static const int cancelPercent = 50;
    static bool attackBufferedInCurrentMove = false;

    Weapon* activeWeapon = (P->GetActualWeapon() == Weapon1) ? P->GetWeapon1() : P->GetWeapon2();
    if (activeWeapon == nullptr)
    {
        attackBufferedInCurrentMove = false;
        UpdateMoveBasePlayer1();
        return;
    }

    if (IsBackward)
    {
        attackBufferedInCurrentMove = false;
        UpdateMoveBasePlayer1();
        return;
    }

    MoveSetWeapons nsr = activeWeapon->GetMoveSet();
    Move* current = PlayerCombat.GetCurrentMove();
    float now = (float)GetTime();

    const bool moveLeft  = IsKeyDown(Controls.left);
    const bool moveRight = IsKeyDown(Controls.right);

    while (!DirBuffer.empty() && (now - DirBuffer.front().time) > bufferWindow)
    {
        DirBuffer.pop_front();
    }

    KeyboardKey fwdKey  = FlipX ? Controls.left : Controls.right;
    KeyboardKey backKey = FlipX ? Controls.right : Controls.left;

    if (IsKeyPressed(fwdKey))        DirBuffer.push_back({1, now});
    if (IsKeyPressed(backKey))       DirBuffer.push_back({2, now});
    if (IsKeyPressed(Controls.down)) DirBuffer.push_back({3, now});
    if (IsKeyPressed(Controls.up))   DirBuffer.push_back({4, now});

    while (DirBuffer.size() > 10) DirBuffer.pop_front();

    auto hasSequence = [&](int a, int b, int c) -> bool {
        int step = 0;
        for (const auto& item : DirBuffer)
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

    auto configureMoveVisuals = [&](Move* mv, bool flip) {
        float dirSign = flip ? -1.0f : 1.0f;

        DepthSwapStart = 0;
        DepthSwapEnd   = 0;
        *OffSet1Ptr    = *PosPtr;
        *OffSet2Ptr    = *PosPtr;

        auto applyLayerOffset = [&](Vector2& layerPos, float baseX, float baseY, float flipXOff, float flipYOff) {
            layerPos.x = PosPtr->x + (baseX * dirSign) + (flip ? flipXOff : 0.0f);
            layerPos.y = PosPtr->y + baseY + (flip ? flipYOff : 0.0f);
        };

        const std::string weaponName = activeWeapon->GetWeaponName();

        if (weaponName == "PlasmaPiercer")
        {
            if (mv == nsr.Normal1)
            {
                DepthSwapStart = 0;
                DepthSwapEnd   = 999; // Arma por delante de Anim1 (personaje)
                applyLayerOffset(*OffSet1Ptr, 0.0f, 0.0f, -100.0f, 0.0f);
            }
            else if (mv == nsr.Normal2)
            {
                DepthSwapStart = 0;
                DepthSwapEnd   = 999;
                applyLayerOffset(*OffSet1Ptr, 0.0f, 0.0f, -50.0f, 0.0f);
            }
            else if (mv == nsr.Special1)
            {
                DepthSwapStart = 0;
                DepthSwapEnd   = 999;
                applyLayerOffset(*OffSet1Ptr, 0.0f, 0.0f, -50.0f, 0.0f);
            }
        }
        else
        {
            if (mv == nsr.Normal1)
            {
                DepthSwapStart = 0;
                DepthSwapEnd   = 0;
                applyLayerOffset(*OffSet1Ptr, 5.0f, 125.0f, -210.0f, 0.0f);
            }
            else if (mv == nsr.Normal2)
            {
                DepthSwapStart = 5;
                DepthSwapEnd   = 12;
                applyLayerOffset(*OffSet1Ptr, -160.0f, -90.0f, -350.0f, -10.0f);
            }
            else if (mv == nsr.Special1)
            {
                DepthSwapStart = 4;
                DepthSwapEnd   = 14;
                applyLayerOffset(*OffSet1Ptr, 0.0f, 0.0f, 0.0f, 0.0f);
                applyLayerOffset(*OffSet2Ptr, 0.0f, 0.0f, 0.0f, 0.0f);
            }
            else if (mv == nsr.Special2)
            {
                DepthSwapStart = 0;
                DepthSwapEnd   = 0;
                applyLayerOffset(*OffSet1Ptr, 0.0f, 0.0f, 0.0f, 0.0f);
                applyLayerOffset(*OffSet2Ptr, 0.0f, 0.0f, 0.0f, 0.0f);
            }
            else if (mv == nsr.Ultimate)
            {
                DepthSwapStart = 0;
                DepthSwapEnd   = 0;
                applyLayerOffset(*OffSet1Ptr, 0.0f, 0.0f, 0.0f, 0.0f);
            }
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

    auto startMove = [&](Move* next, bool allowFlipChange) {
        if (next == nullptr) return;

        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);

        if (allowFlipChange)
        {
            if (moveLeft && !moveRight)      FlipX = true;
            else if (moveRight && !moveLeft) FlipX = false;
        }

        configureMoveVisuals(next, FlipX);

        if (isSpecial(next))
        {
            SpecialCount++;
        }

        SwordHitApplied = false;
        attackBufferedInCurrentMove = false;
        PlayerCombat.SetPrevMove(PlayerCombat.GetCurrentMove());
        PlayerCombat.SetCurrentMove(next);
        if (!PlayerCombat.ValidateMove()) return;

        P->SetIsAttack(true);
        BufferedNext = nullptr;

        if (isSpecial(next))
        {
            DirBuffer.clear();
        }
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

        if (current == nsr.Normal1)
        {
            configureMoveVisuals(current, FlipX);
        }

        if (IsKeyPressed(Controls.weaponAttack))
        {
            attackBufferedInCurrentMove = true;
        }

        if (attackBufferedInCurrentMove && SpecialCount < 2)
        {
            Move* candidate = resolveMove(current);
            if (candidate != nullptr && current->CanChainInto(candidate->GetAtName()))
            {
                BufferedNext = candidate;
            }
        }

        int total1 = current->GetAnimation1() ? current->GetAnimation1()->totalFrames : 1;
        int cancelFrame = (total1 * cancelPercent) / 100;

        if (BufferedNext != nullptr && SwordHitApplied && state.CurrentFrame1 >= cancelFrame)
        {
            startMove(BufferedNext, false);
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }

        if (animFinished(current, state))
        {
            if (BufferedNext != nullptr && SwordHitApplied)
            {
                startMove(BufferedNext, false);
                PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
                return;
            }

            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, true);
            PlayerCombat.SetPrevMove(nullptr);
            PlayerCombat.SetCurrentMove(nullptr);
            DepthSwapStart              = 0;
            DepthSwapEnd                = 0;
            *OffSet1Ptr                 = *PosPtr;
            *OffSet2Ptr                 = *PosPtr;
            BufferedNext                = nullptr;
            attackBufferedInCurrentMove = false;
            SpecialCount                = 0;
            SwordHitApplied             = false;
            P->SetIsAttack(false);
            return;
        }

        PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
        return;
    }

    attackBufferedInCurrentMove = false;

    if (IsKeyPressed(Controls.weaponAttack))
    {
        SpecialCount = 0;
        SwordHitApplied = false;
        Move* initial = resolveMove(nullptr);
        if (initial == nsr.Normal1)
        {
            startMove(initial, true);
            PlayerCombat.ExecuteMove(DepthSwapStart, DepthSwapEnd, FlipX, Rotation, false, true, false);
            return;
        }
    }

    UpdateMoveBasePlayer1();
}