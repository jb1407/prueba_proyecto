#include "enemyAI.hpp"
#include <cmath>
#include <cstdlib>

namespace {
float DistanceBetween(Vector2 a, Vector2 b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    return std::sqrt(dx * dx + dy * dy);
}

bool IsWithinAttackRange(Vector2 pos, Vector2 targetPos, float atkRange) {
    return DistanceBetween(pos, targetPos) <= atkRange;
}
} // namespace

EnemyAI::EnemyAI(float startX, float startY, AssetManager& assets, Difficulty diff) {
    size = { 115.0f, 200.0f };
    currentDifficulty = diff;
    health = 200.0f;
    maxHealth = 200.0f;
    damageMultiplier = 1.0f;

    switch (currentDifficulty) {
        case Difficulty::EASY:
            speed = { 5.5f, 5.5f };
            reactionDelay = 0.35f;
            attackRange = 140.0f;
            alertRange = 300.0f;
            damageMultiplier = 1.0f;
            pickupSeekFactor = 1.0f;
            break;

        case Difficulty::MEDIUM:
            speed = { 6.5f, 6.5f };
            reactionDelay = 0.25f;
            attackRange = 165.0f;
            alertRange = 450.0f;
            damageMultiplier = 1.00f;
            pickupSeekFactor = 1.30f;
            break;

        case Difficulty::HARD:
            speed = { 8.0f, 8.0f };
            reactionDelay = 0.15f;
            attackRange = 190.0f;
            alertRange = 600.0f;
            damageMultiplier = 1.0f;
            pickupSeekFactor = 1.75f;
            break;
    }

    currentAction = AIAction::IDLE;
    comboStage = 0;
    playerAttackCounter = 0;
    reactionTimer = 0.0f;
    actionDurationTimer = 0.0f;
    moveDir = { 0.0f, 0.0f };
    hasWeapon = false;
    weaponTimer = 0.0f;
    hasActivePickup = false;
    activePickupPos = { 0.0f, 0.0f };

    CPUPosition = { startX, startY };
    CPUOffSet1 = CPUPosition;
    CPUOffSet2 = CPUPosition;
    position = CPUPosition;
    lastTargetPos = CPUPosition;

    moveSet = moveSetData.CharacterMoveSetDefault(assets, &CPUPosition);
    weaponMoves = moveSetData.NeonSwordRedMoves(assets, &CPUPosition, &CPUOffSet1, &CPUOffSet2);
    cpuCombat.SetCurrentMove(moveSet.Standing);

    decisionTreeRoot = BuildDecisionTree(currentDifficulty);
}

EnemyAI::~EnemyAI() {
    MTreeNode<DecisionKey>::destroy_tree(decisionTreeRoot);
}

bool EnemyAI::IsAttackAction(AIAction action) const {
    return action == AIAction::ATTACK_PUNCH ||
           action == AIAction::ATTACK_LIGHT ||
           action == AIAction::ATTACK_HEAVY ||
           action == AIAction::SPECIAL_1 ||
           action == AIAction::SPECIAL_2;
}

Move* EnemyAI::GetMoveForAction(AIAction action) const {
    switch (action) {
        case AIAction::ATTACK_PUNCH: return moveSet.Punch;
        case AIAction::ATTACK_LIGHT: return weaponMoves.Normal1;
        case AIAction::ATTACK_HEAVY: return weaponMoves.Normal2;
        case AIAction::SPECIAL_1:    return weaponMoves.Special1;
        case AIAction::SPECIAL_2:    return weaponMoves.Special2;
        default:                     return nullptr;
    }
}

MTreeNode<DecisionKey>* EnemyAI::BuildDecisionTree(Difficulty diff) {
    switch (diff) {
        case Difficulty::EASY:   return BuildEasyTree();
        case Difficulty::MEDIUM: return BuildMediumTree();
        case Difficulty::HARD:   return BuildHardTree();
    }
    return BuildMediumTree();
}

// Subárbol común de encadenamiento:
// comboStage == 1 (tras Punch):    probabilidad de seguir con Thrust o cortar (IDLE)
// comboStage == 2 (tras Thrust):   probabilidad de seguir con RotaryCut o cortar (IDLE)
// comboStage == 3 (tras RotaryCut): probabilidad de rematar con Special1/Special2 o cortar (IDLE)
MTreeNode<DecisionKey>* EnemyAI::BuildComboChainSubtree(
    MTreeNode<DecisionKey>* fallbackNeutralNode,
    int followUpChance,
    int specialChance
) {
    auto* leafStopAfterPunch  = new MTreeNode<DecisionKey>(DecisionKey(AIAction::IDLE));
    auto* leafChainThrust     = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_LIGHT));

    auto* leafStopAfterThrust = new MTreeNode<DecisionKey>(DecisionKey(AIAction::IDLE));
    auto* leafChainRotary     = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_HEAVY));

    auto* leafStopAfterRotary = new MTreeNode<DecisionKey>(DecisionKey(AIAction::IDLE));
    auto* leafSpecial1        = new MTreeNode<DecisionKey>(DecisionKey(AIAction::SPECIAL_1));
    auto* leafSpecial2        = new MTreeNode<DecisionKey>(DecisionKey(AIAction::SPECIAL_2));

    const float atkRange = attackRange;

    // 1. Elección entre CrimsonOrbit (50%) y NeonBurst (50%) al rematar
    auto* nodePickSpecial = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 50;
        }
    ));
    nodePickSpecial->append_child(leafSpecial1);
    leafSpecial1->add_right_sibling(leafSpecial2);

    // 2. Tras RotaryCut (stage 3): margen de rango amplio y buena chance de rematar con especial
    auto* nodeRotaryFollowUp = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange, specialChance](Vector2 pos, Vector2 pPos, bool, int, int) {
            return IsWithinAttackRange(pos, pPos, atkRange * 1.45f) && ((std::rand() % 100) < specialChance);
        }
    ));
    nodeRotaryFollowUp->append_child(nodePickSpecial);
    nodePickSpecial->add_right_sibling(leafStopAfterRotary);

    // 3. Tras Thrust (stage 2): ¿encadena a RotaryCut o termina el combo?
    auto* nodeThrustFollowUp = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange, followUpChance](Vector2 pos, Vector2 pPos, bool, int, int) {
            return IsWithinAttackRange(pos, pPos, atkRange * 1.25f) && ((std::rand() % 100) < followUpChance);
        }
    ));
    nodeThrustFollowUp->append_child(leafChainRotary);
    leafChainRotary->add_right_sibling(leafStopAfterThrust);

    // 4. Tras Punch (stage 1): ¿encadena a Thrust o termina el combo?
    int punchToThrustChance = followUpChance / 2;
    auto* nodePunchFollowUp = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange, punchToThrustChance](Vector2 pos, Vector2 pPos, bool, int, int) {
            return IsWithinAttackRange(pos, pPos, atkRange * 1.10f) && ((std::rand() % 100) < punchToThrustChance);
        }
    ));
    nodePunchFollowUp->append_child(leafChainThrust);
    leafChainThrust->add_right_sibling(leafStopAfterPunch);

    // Enrutador por etapa del combo
    auto* nodeStage3 = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int stage) { return stage == 3; }
    ));
    nodeStage3->append_child(nodeRotaryFollowUp);
    nodeRotaryFollowUp->add_right_sibling(fallbackNeutralNode);

    auto* nodeStage2 = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int stage) { return stage == 2; }
    ));
    nodeStage2->append_child(nodeThrustFollowUp);
    nodeThrustFollowUp->add_right_sibling(nodeStage3);

    auto* nodeStage1 = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int stage) { return stage == 1; }
    ));
    nodeStage1->append_child(nodePunchFollowUp);
    nodePunchFollowUp->add_right_sibling(nodeStage2);

    return nodeStage1;
}

MTreeNode<DecisionKey>* EnemyAI::BuildEasyTree() {
    auto* leafStartPunch  = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_PUNCH));
    auto* leafStartThrust = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_LIGHT));
    auto* leafIdle        = new MTreeNode<DecisionKey>(DecisionKey(AIAction::IDLE));
    auto* leafApproach    = new MTreeNode<DecisionKey>(DecisionKey(AIAction::APPROACH));

    const float atkRange = attackRange;

    // Inicio de ataque desde neutro: 40% Puño, 60% Estocada base (Thrust)
    auto* nodeStarterAttack = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 40;
        }
    ));
    nodeStarterAttack->append_child(leafStartPunch);
    leafStartPunch->add_right_sibling(leafStartThrust);

    // Dentro del rango: 65% inicia cadena, 35% IDLE
    auto* nodeCloseAttackChance = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 65;
        }
    ));
    nodeCloseAttackChance->append_child(nodeStarterAttack);
    nodeStarterAttack->add_right_sibling(leafIdle);

    // Fuera del rango: APPROACH
    auto* nodeCheckRange = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange](Vector2 pos, Vector2 pPos, bool, int, int) {
            return IsWithinAttackRange(pos, pPos, atkRange);
        }
    ));
    nodeCheckRange->append_child(nodeCloseAttackChance);
    nodeCloseAttackChance->add_right_sibling(leafApproach);

    // En EASY: baja probabilidad de encadenar (35%) y baja de especial (20%)
    return BuildComboChainSubtree(nodeCheckRange, 35, 20);
}

MTreeNode<DecisionKey>* EnemyAI::BuildMediumTree() {
    auto* leafRetreatClose    = new MTreeNode<DecisionKey>(DecisionKey(AIAction::RETREAT));
    auto* leafRetreatPressure = new MTreeNode<DecisionKey>(DecisionKey(AIAction::RETREAT));
    auto* leafStartPunch      = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_PUNCH));
    auto* leafStartThrust     = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_LIGHT));
    auto* leafDashForward     = new MTreeNode<DecisionKey>(DecisionKey(AIAction::DASH_FORWARD));
    auto* leafApproach        = new MTreeNode<DecisionKey>(DecisionKey(AIAction::APPROACH));

    const float atkRange = attackRange;

    // Inicio de ataque desde neutro: 30% Puño, 70% Estocada base (Thrust)
    auto* nodeStarterAttack = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 30;
        }
    ));
    nodeStarterAttack->append_child(leafStartPunch);
    leafStartPunch->add_right_sibling(leafStartThrust);

    // A corta distancia: 20% retrocede para dar aire, 80% inicia ataque
    auto* nodeCloseMix = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 40;
        }
    ));
    nodeCloseMix->append_child(leafRetreatClose);
    leafRetreatClose->add_right_sibling(nodeStarterAttack);

    // A mayor distancia: APPROACH (45%) - DASH_FORWARD (55%)
    auto* nodeFarMovement = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 55;
        }
    ));
    nodeFarMovement->append_child(leafDashForward);
    leafDashForward->add_right_sibling(leafApproach);

    // Rango cercano táctico
    auto* nodeCloseRange = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange](Vector2 pos, Vector2 pPos, bool, int, int) {
            float closeLimit = (atkRange > 150.0f) ? atkRange : 150.0f;
            return DistanceBetween(pos, pPos) <= closeLimit;
        }
    ));
    nodeCloseRange->append_child(nodeCloseMix);
    nodeCloseMix->add_right_sibling(nodeFarMovement);

    // Retroceso solo si encadenas varios ataques seguidos (atkCount >= 6)
    auto* nodeCheckPressure = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int atkCount, int) {
            return atkCount >= 6;
        }
    ));
    nodeCheckPressure->append_child(leafRetreatPressure);
    leafRetreatPressure->add_right_sibling(nodeCloseRange);

    // En MEDIUM: 60% encadena a RotaryCut, 45% remata con especial
    return BuildComboChainSubtree(nodeCheckPressure, 65, 50);
}

MTreeNode<DecisionKey>* EnemyAI::BuildHardTree() {
    auto* leafBlock         = new MTreeNode<DecisionKey>(DecisionKey(AIAction::BLOCK));
    auto* leafRetreat       = new MTreeNode<DecisionKey>(DecisionKey(AIAction::RETREAT));
    auto* leafRetreatGlobal = new MTreeNode<DecisionKey>(DecisionKey(AIAction::RETREAT));
    auto* leafStartPunch    = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_PUNCH));
    auto* leafStartThrust   = new MTreeNode<DecisionKey>(DecisionKey(AIAction::ATTACK_LIGHT));
    auto* leafDashForward   = new MTreeNode<DecisionKey>(DecisionKey(AIAction::DASH_FORWARD));
    auto* leafApproach      = new MTreeNode<DecisionKey>(DecisionKey(AIAction::APPROACH));

    const float atkRange = attackRange;

    // Inicio de ataque desde neutro: 20% Puño rápido, 80% Estocada base (Thrust)
    auto* nodeStarterAttack = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 20;
        }
    ));
    nodeStarterAttack->append_child(leafStartPunch);
    leafStartPunch->add_right_sibling(leafStartThrust);

    // Probabilidad táctica a corta distancia: solo 10% RETREAT, 90% inicia ataque
    auto* nodeTacticalMix = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 10;
        }
    ));
    nodeTacticalMix->append_child(leafRetreat);
    leafRetreat->add_right_sibling(nodeStarterAttack);

    // Persecución: 70% DASH_FORWARD, 30% APPROACH
    auto* nodeFarAggression = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int, int) {
            return (std::rand() % 100) < 70;
        }
    ));
    nodeFarAggression->append_child(leafDashForward);
    leafDashForward->add_right_sibling(leafApproach);

    // Rango táctico cercano (<= atkRange)
    auto* nodeCloseRange = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange](Vector2 pos, Vector2 pPos, bool, int, int) {
            return DistanceBetween(pos, pPos) <= atkRange;
        }
    ));
    nodeCloseRange->append_child(nodeTacticalMix);
    nodeTacticalMix->add_right_sibling(nodeFarAggression);

    // Presión por ataques sostenidos del jugador (atkCount >= 5)
    auto* nodeCheckRetreat = new MTreeNode<DecisionKey>(DecisionKey(
        [](Vector2, Vector2, bool, int atkCount, int) {
            return atkCount >= 5;
        }
    ));
    nodeCheckRetreat->append_child(leafRetreatGlobal);
    leafRetreatGlobal->add_right_sibling(nodeCloseRange);

    // Bloqueo defensivo solo si el jugador ataca muy cerca y con probabilidad moderada (35%)
    auto* nodeCheckBlock = new MTreeNode<DecisionKey>(DecisionKey(
        [atkRange](Vector2 pos, Vector2 pPos, bool attacking, int, int) {
            return attacking && DistanceBetween(pos, pPos) <= (atkRange * 0.85f) && ((std::rand() % 100) < 35);
        }
    ));
    nodeCheckBlock->append_child(leafBlock);
    leafBlock->add_right_sibling(nodeCheckRetreat);

    // En HARD: 75% encadena a RotaryCut, 65% remata con CrimsonOrbit / NeonBurst
    return BuildComboChainSubtree(nodeCheckBlock, 80, 65);
}

AIAction EnemyAI::EvaluateTree(Vector2 targetPos, bool isTargetAttacking,
                               bool hasPickupActive, Vector2 pickupPos) {
    hasActivePickup = hasPickupActive;
    activePickupPos = pickupPos;

    if (isTargetAttacking) {
        playerAttackCounter++;
    } else {
        if (playerAttackCounter > 0) {
            playerAttackCounter--;
        }
    }

    Vector2 currentPos = {
        CPUPosition.x + size.x * 0.5f,
        CPUPosition.y + size.y * 0.5f
    };

    // Si está desarmado y el pickup está activo, evalúa si está más cerca del arma que del jugador
    if (!hasWeapon && hasActivePickup && comboStage == 0) {
        float distToPickup = DistanceBetween(currentPos, activePickupPos);
        float distToPlayer = DistanceBetween(currentPos, targetPos);
        if (distToPickup <= distToPlayer * pickupSeekFactor) {
            return AIAction::SEEK_PICKUP;
        }
    }

    if (decisionTreeRoot == nullptr) {
        return AIAction::IDLE;
    }

    MTreeNode<DecisionKey>* current = decisionTreeRoot;

    while (current != nullptr) {
        const DecisionKey& key = current->get_key();

        if (key.type == NodeType::ACTION) {
            return key.action;
        }

        MTreeNode<DecisionKey>* trueBranch = current->get_first_child();
        MTreeNode<DecisionKey>* falseBranch = (trueBranch != nullptr) ? trueBranch->get_right_sibling() : nullptr;

        bool condResult = key.condition
            ? key.condition(currentPos, targetPos, isTargetAttacking, playerAttackCounter, comboStage)
            : false;

        if (condResult) {
            current = trueBranch;
        } else {
            current = (falseBranch != nullptr) ? falseBranch : trueBranch;
        }
    }

    return AIAction::IDLE;
}

void EnemyAI::ApplyHitFrom(float attackerCenterX, float amount, float stunDuration) {
    if (invulnTimer > 0.0f) return;

    TakeDamage(amount);
    float myCenterX = CPUPosition.x + size.x * 0.5f;
    knockbackDirX = (attackerCenterX <= myCenterX) ? 1.0f : -1.0f;
    hitStunTimer = stunDuration;
    invulnTimer = 0.0f;
    knockbackTimer = 0.0f;
    blinkAccum = 0.0f;
    drawVisible = true;
    currentAction = AIAction::IDLE;
    comboStage = 0;
    attackHitApplied = false;
    attackHitbox.SetActive(false);
    ResetVisualOffsets();
}

void EnemyAI::ApplyHitFrom(float attackerCenterX, float amount, bool isPunchHit, float stunDuration) {
    if (invulnTimer > 0.0f) return;

    TakeDamage(amount);
    float myCenterX = CPUPosition.x + size.x * 0.5f;
    knockbackDirX = (attackerCenterX <= myCenterX) ? 1.0f : -1.0f;

    currentAction = AIAction::IDLE;
    comboStage = 0;
    attackHitApplied = false;
    attackHitbox.SetActive(false);
    ResetVisualOffsets();

    if (isPunchHit) {
        // Puño: expulsión inmediata + invulnerabilidad sin ventana de stun para combo
        hitStunTimer = 0.0f;
        knockbackTimer = 0.16f;
        invulnTimer = 2.5f;
        blinkAccum = 0.0f;
        drawVisible = true;
    } else {
        // Espada: 0.5s de stun para encadenar ataques; al terminar se aplica expulsión e invulnerabilidad
        if (hitStunTimer <= 0.0f) {
            hitStunTimer = stunDuration;
        }
        invulnTimer = 0.0f;
        knockbackTimer = 0.0f;
        blinkAccum = 0.0f;
        drawVisible = true;
    }
}

void EnemyAI::Update(Vector2 targetPos, bool isTargetAttacking, int screenWidth, int screenHeight,
                     bool hasPickupActive, Vector2 pickupPos) {
    float dt = GetFrameTime();
    lastTargetPos = targetPos;
    hasActivePickup = hasPickupActive;
    activePickupPos = pickupPos;

    if (hasWeapon) {
        weaponTimer -= dt;
        if (weaponTimer <= 0.0f) {
            UnequipWeapon();
        }
    }

    // Invulnerabilidad (corre después de salir del stun)
    if (invulnTimer > 0.0f) {
        invulnTimer -= dt;
        if (invulnTimer < 0.0f) invulnTimer = 0.0f;
        blinkAccum += dt;
        if (blinkAccum >= 0.07f) {
            blinkAccum = 0.0f;
            drawVisible = !drawVisible;
        }
    } else if (hitStunTimer <= 0.0f) {
        blinkAccum = 0.0f;
        drawVisible = true;
    }

    // 1. Stun (1.0s): se queda quieto recibiendo el combo sin invulnerabilidad
    if (hitStunTimer > 0.0f) {
        hitStunTimer -= dt;
        drawVisible = true;
        if (hitStunTimer <= 0.0f) {
            hitStunTimer = 0.0f;
            knockbackTimer = 0.16f; // Sale expulsado al terminar el segundo de stun
            invulnTimer = 2.5f;     // Comienza la invulnerabilidad tras la expulsión
            blinkAccum = 0.0f;
            drawVisible = false;
        } else {
            currentAction = AIAction::IDLE;
            attackHitbox.SetActive(false);
            RunMove(moveSet.Standing, 0.0f, 0.0f);
            return;
        }
    }

    // 2. Expulsión horizontal al terminar el stun
    if (knockbackTimer > 0.0f) {
        knockbackTimer -= dt;
        if (knockbackTimer < 0.0f) knockbackTimer = 0.0f;
        CPUPosition.x += knockbackDirX * 1450.0f * dt;
        position = CPUPosition;
        ClampToScreen(screenWidth, screenHeight);
        currentAction = AIAction::IDLE;
        attackHitbox.SetActive(false);
        RunMove(moveSet.Standing, 0.0f, 0.0f);
        return;
    }

    reactionTimer += dt;
    if (actionDurationTimer > 0.0f) {
        actionDurationTimer -= dt;
    }

    // Comprobar si el ataque actual ya alcanzó su ventana de cancelación/cierre (>= 70% de frames)
    bool readyToChainOrFinishAttack = false;
    if (IsAttackAction(currentAction)) {
        Move* activeMove = GetMoveForAction(currentAction);
        if (activeMove != nullptr && activeMove->GetAnimation1() != nullptr) {
            int totalFrames = activeMove->GetAnimation1()->totalFrames;
            int currentFrame = cpuCombat.GetAnimState().CurrentFrame1;
            int cancelFrame = (totalFrames * 70) / 100;
            if (currentFrame >= cancelFrame) {
                readyToChainOrFinishAttack = true;
            }
        } else {
            readyToChainOrFinishAttack = true;
        }
    }

    bool canDecideNeutral = (!IsAttackAction(currentAction) && reactionTimer >= reactionDelay && actionDurationTimer <= 0.0f);

    if (readyToChainOrFinishAttack || canDecideNeutral) {
        AIAction nextAction = EvaluateTree(targetPos, isTargetAttacking, hasActivePickup, activePickupPos);
        bool isSwordAction = (nextAction == AIAction::ATTACK_LIGHT ||
                              nextAction == AIAction::ATTACK_HEAVY ||
                              nextAction == AIAction::SPECIAL_1 ||
                              nextAction == AIAction::SPECIAL_2);
        if (!hasWeapon && isSwordAction) {
            nextAction = IsWithinAttackRange(
                             { CPUPosition.x + size.x * 0.5f, CPUPosition.y + size.y * 0.5f },
                             targetPos,
                             attackRange)
                             ? AIAction::ATTACK_PUNCH
                             : AIAction::IDLE;
            comboStage = 0;
        }

        // Si venimos de un ataque que NO conectó, no permitimos encadenar otro ataque,
        // excepto rematar con un especial tras ATTACK_HEAVY (RotaryCut)
        bool isSpecialFinisherFromHeavy = (currentAction == AIAction::ATTACK_HEAVY) &&
                                          (nextAction == AIAction::SPECIAL_1 || nextAction == AIAction::SPECIAL_2);
        if (IsAttackAction(currentAction) && IsAttackAction(nextAction) && !attackHitApplied && !isSpecialFinisherFromHeavy) {
            nextAction = AIAction::IDLE;
            comboStage = 0;
        }

        // Validar encadenamiento usando CanChainInto cuando venimos de un golpe de espada
        Move* prevMove = GetMoveForAction(currentAction);
        Move* nextMove = GetMoveForAction(nextAction);
        if (comboStage >= 2 && prevMove != nullptr && nextMove != nullptr) {
            if (!prevMove->CanChainInto(nextMove->GetAtName())) {
                nextAction = AIAction::IDLE;
                comboStage = 0;
            }
        }

        currentAction = nextAction;
        reactionTimer = 0.0f;

        if (currentAction == AIAction::SEEK_PICKUP) {
            comboStage = 0;
            attackHitApplied = false;
        } else if (currentAction == AIAction::ATTACK_PUNCH) {
            comboStage = 1;
            actionDurationTimer = 0.25f;
        } else if (currentAction == AIAction::ATTACK_LIGHT) {
            comboStage = 2;
            actionDurationTimer = 0.25f;
        } else if (currentAction == AIAction::ATTACK_HEAVY) {
            comboStage = 3;
            actionDurationTimer = 0.35f;
        } else if (currentAction == AIAction::SPECIAL_1 || currentAction == AIAction::SPECIAL_2) {
            // El especial cierra la cadena tras ejecutarse
            comboStage = 0;
            actionDurationTimer = 0.55f;
        } else if (currentAction == AIAction::RETREAT || currentAction == AIAction::BLOCK) {
            comboStage = 0;
            attackHitApplied = false;
            currentAction = AIAction::RETREAT;
            actionDurationTimer = 0.35f;
        } else if (currentAction == AIAction::DASH_FORWARD) {
            comboStage = 0;
            attackHitApplied = false;
            actionDurationTimer = 0.35f;
        } else {
            comboStage = 0;
            attackHitApplied = false;
        }
    }

    if (!hasWeapon && (currentAction == AIAction::ATTACK_LIGHT ||
                       currentAction == AIAction::ATTACK_HEAVY ||
                       currentAction == AIAction::SPECIAL_1 ||
                       currentAction == AIAction::SPECIAL_2)) {
        currentAction = AIAction::IDLE;
        comboStage = 0;
        attackHitApplied = false;
        attackHitbox.SetActive(false);
        ResetVisualOffsets();
    }

    ExecuteAction(currentAction, targetPos, dt, screenWidth, screenHeight);
}

void EnemyAI::ClampToScreen(int screenWidth, int screenHeight) {
    if (CPUPosition.x < 0.0f) CPUPosition.x = 0.0f;
    if (CPUPosition.y < 0.0f) CPUPosition.y = 0.0f;
    if (CPUPosition.x + size.x > (float)screenWidth) CPUPosition.x = (float)screenWidth - size.x;
    if (CPUPosition.y + size.y > (float)screenHeight) CPUPosition.y = (float)screenHeight - size.y;

    position = CPUPosition;
}

void EnemyAI::ResetVisualOffsets() {
    depthSwapStart = 0;
    depthSwapEnd = 0;
    CPUOffSet1 = CPUPosition;
    CPUOffSet2 = CPUPosition;
}

void EnemyAI::ConfigureSwordVisuals(Move* mv) {
    float dirSign = flipX ? -1.0f : 1.0f;
    ResetVisualOffsets();

    auto applyLayerOffset = [&](Vector2& layerPos, float baseX, float baseY, float flipXOff, float flipYOff) {
        layerPos.x = CPUPosition.x + (baseX * dirSign) + (flipX ? flipXOff : 0.0f);
        layerPos.y = CPUPosition.y + baseY + (flipX ? flipYOff : 0.0f);
    };

    if (mv == weaponMoves.Normal1) { // --- THRUST ---
        depthSwapStart = 0;
        depthSwapEnd = 0;
        applyLayerOffset(CPUOffSet1, 5.0f, 125.0f, -115.0f, 0.0f);
    } else if (mv == weaponMoves.Normal2) { // --- ROTARY CUT ---
        depthSwapStart = 5;
        depthSwapEnd = 12;
        applyLayerOffset(CPUOffSet1, -160.0f, -90.0f, -250.0f, 20.0f);
    } else if (mv == weaponMoves.Special1) { // --- CRIMSON ORBIT ---
        depthSwapStart = 4;
        depthSwapEnd = 14;
        applyLayerOffset(CPUOffSet1, -110.0f, -60.0f, -140.0f, 0.0f);
        applyLayerOffset(CPUOffSet2, -130.0f, -55.0f, -150.0f, 0.0f);
    } else if (mv == weaponMoves.Special2) { // --- NEON BURST ---
        depthSwapStart = 0;
        depthSwapEnd = 0;
        applyLayerOffset(CPUOffSet1, 0.0f, 0.0f, 0.0f, 0.0f);
        applyLayerOffset(CPUOffSet2, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

void EnemyAI::FaceTarget(Vector2 targetPos) {
    float enemyCenterX = CPUPosition.x + size.x * 0.5f;
    if (targetPos.x < enemyCenterX - 0.5f) flipX = true;
    else if (targetPos.x > enemyCenterX + 0.5f) flipX = false;
}

void EnemyAI::UpdateAttackHitbox(Vector2 targetCenter) {
    bool isAttacking = IsAttackAction(currentAction);

    if (isAttacking && currentAction != lastAttackAction) {
        attackHitApplied = false;
    }
    lastAttackAction = isAttacking ? currentAction : AIAction::IDLE;

    if (!isAttacking) {
        attackHitbox.SetActive(false);
        attackHitApplied = false;
        return;
    }

    int frame = GetCurrentFrame1();
    float w = 200.0f;
    float h = 35.0f;
    float offsetY = 120.0f;
    float gapX = 5.0f;
    bool centerOnEnemy = false;
    bool windowActive = false;

    if (IsUsingPunch()) {
        w = 55.0f;
        h = 45.0f;
        offsetY = 100.0f;
        gapX = 5.0f;
        windowActive = (frame >= 2 && frame <= 3);
    } else if (IsUsingThrust()) {
        w = 200.0f;
        h = 35.0f;
        offsetY = 120.0f;
        gapX = 5.0f;
        windowActive = (frame >= 2 && frame <= 4);
    } else if (IsUsingRotaryCut()) {
        if (frame >= 1 && frame <= 2) {
            w = 140.0f;
            h = 120.0f;
            offsetY = 10.0f;
            gapX = -15.0f;
            windowActive = true;
        } else if (frame >= 3 && frame <= 4) {
            w = 200.0f;
            h = 200.0f;
            offsetY = 0.0f;
            gapX = 10.0f;
            windowActive = true;
        } else if (frame >= 5 && frame <= 6) {
            w = 140.0f;
            h = 140.0f;
            offsetY = 55.0f;
            gapX = 0.0f;
            windowActive = true;
        }
    } else if (IsUsingCrimsonOrbit() || IsUsingNeonBurst()) {
        centerOnEnemy = true;
        w = 240.0f;
        h = 220.0f;
        windowActive = (frame >= 4 && frame <= 8);
    }

    attackHitbox.SetActive(windowActive);
    if (!windowActive) {
        return;
    }

    float hitX = 0.0f;
    float hitY = 0.0f;

    if (centerOnEnemy) {
        hitX = (CPUPosition.x + size.x * 0.5f) - (w * 0.5f);
        hitY = (CPUPosition.y + size.y * 0.5f) - (h * 0.5f);
    } else {
        float enemyCenterX = CPUPosition.x + size.x * 0.5f;
        bool enemyFacesLeft = (enemyCenterX > targetCenter.x);
        hitX = enemyFacesLeft
                   ? (CPUPosition.x - w - gapX)
                   : (CPUPosition.x + size.x + gapX);
        hitY = CPUPosition.y + offsetY;
    }

    attackHitbox = Hitbox(hitX, hitY, w, h, true);
}

bool EnemyAI::TryApplyAttackHit(const Rectangle& playerHurtboxRect, int& outDamage, float& outEnergyGain) {
    if (!attackHitbox.IsActive() || attackHitApplied) {
        return false;
    }

    if (attackHitbox.CheckCollision(playerHurtboxRect)) {
        if (currentAction == AIAction::SPECIAL_2) {
            outDamage = 7;
            outEnergyGain = 3.0f;
        } else if (currentAction == AIAction::SPECIAL_1) {
            outDamage = 5;
            outEnergyGain = 3.0f;
        } else if (currentAction == AIAction::ATTACK_HEAVY) {
            outDamage = 5;
            outEnergyGain = 2.0f;
        } else if (currentAction == AIAction::ATTACK_LIGHT) {
            outDamage = 3;
            outEnergyGain = 2.0f;
        } else {
            outDamage = 1;
            outEnergyGain = 1.0f;
        }
        attackHitApplied = true;
        return true;
    }

    return false;
}

void EnemyAI::RunMove(Move* targetMove, float dx, float dy) {
    if (targetMove == nullptr) return;

    Move* current = cpuCombat.GetCurrentMove();
    Animation* anim1 = targetMove->GetAnimation1();
    if (anim1 == nullptr) return;

    bool isSwordMove = (targetMove == weaponMoves.Normal1 ||
                        targetMove == weaponMoves.Normal2 ||
                        targetMove == weaponMoves.Special1 ||
                        targetMove == weaponMoves.Special2);
    if (isSwordMove) {
        ConfigureSwordVisuals(targetMove);
    } else {
        ResetVisualOffsets();
    }

    if (current != targetMove) {
        cpuCombat.SetCurrentMove(targetMove);
        cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
    }

    if (!cpuCombat.ValidateMove()) return;

    bool finishedAnim = (cpuCombat.GetAnimState().CurrentFrame1 == anim1->totalFrames - 1);

    CPUPosition.x += dx;
    CPUPosition.y += dy;
    position = CPUPosition;

    if (isSwordMove) {
        ConfigureSwordVisuals(targetMove);
    } else {
        ResetVisualOffsets();
    }

    cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, false, true, false);

    if (finishedAnim) {
        attackHitbox.SetActive(false);
        attackHitApplied = false;
        cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
        ResetVisualOffsets();
    }
}

void EnemyAI::ExecuteAction(AIAction action, Vector2 targetPos, float dt, int screenWidth, int screenHeight) {
    (void)dt;

    Vector2 enemyCenter = {
        CPUPosition.x + size.x * 0.5f,
        CPUPosition.y + size.y * 0.5f
    };
    float dx = targetPos.x - enemyCenter.x;
    float dy = targetPos.y - enemyCenter.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    switch (action) {
        case AIAction::SEEK_PICKUP: {
            if (!hasWeapon && hasActivePickup) {
                float pDx = activePickupPos.x - enemyCenter.x;
                float pDy = activePickupPos.y - enemyCenter.y;
                float pDist = std::sqrt(pDx * pDx + pDy * pDy);
                if (pDist > 4.0f) {
                    moveDir = { pDx / pDist, pDy / pDist };
                    if (std::fabs(pDx) > 0.5f) {
                        flipX = (activePickupPos.x < enemyCenter.x);
                    }
                    float vx = moveDir.x * speed.x;
                    float vy = moveDir.y * speed.y;
                    RunMove(moveSet.Walk, vx, vy);
                } else {
                    moveDir = { 0.0f, 0.0f };
                    RunMove(moveSet.Standing, 0.0f, 0.0f);
                }
            } else {
                moveDir = { 0.0f, 0.0f };
                FaceTarget(targetPos);
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::APPROACH: {
            if (dist > 0.0001f) {
                moveDir = { dx / dist, dy / dist };
                if (std::fabs(dx) > 0.5f) {
                    flipX = (targetPos.x < enemyCenter.x);
                }
                float vx = moveDir.x * speed.x;
                float vy = moveDir.y * speed.y;
                RunMove(moveSet.Walk, vx, vy);
            } else {
                moveDir = { 0.0f, 0.0f };
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::DASH_FORWARD: {
            if (dist > 0.0001f) {
                moveDir = { dx / dist, dy / dist };
                if (std::fabs(dx) > 0.5f) {
                    flipX = (targetPos.x < enemyCenter.x);
                }
                float vx = moveDir.x * (speed.x * 2.2f);
                float vy = moveDir.y * (speed.y * 2.2f);
                RunMove(moveSet.BackWard, vx, vy);
            } else {
                moveDir = { 0.0f, 0.0f };
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::RETREAT: {
            float awayX = enemyCenter.x - targetPos.x;
            float awayY = enemyCenter.y - targetPos.y;
            float awayLen = std::sqrt(awayX * awayX + awayY * awayY);
            if (awayLen > 0.0001f) {
                moveDir = { awayX / awayLen, awayY / awayLen };
                if (std::fabs(dx) > 0.5f) {
                    flipX = (targetPos.x < enemyCenter.x);
                }
                float vx = moveDir.x * (speed.x * 1.4f);
                float vy = moveDir.y * (speed.y * 1.4f);
                RunMove(moveSet.BackWard, vx, vy);
            } else {
                moveDir = { 0.0f, 0.0f };
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);

            if (CPUPosition.x <= 0.0f ||
                CPUPosition.x >= (float)screenWidth - size.x ||
                CPUPosition.y <= 0.0f ||
                CPUPosition.y >= (float)screenHeight - size.y) {
                actionDurationTimer = 0.0f;
            }
            break;
        }

        case AIAction::ATTACK_PUNCH: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            RunMove(moveSet.Punch, 0.0f, 0.0f);
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::ATTACK_LIGHT: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            if (!hasWeapon) {
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            } else {
                RunMove(weaponMoves.Normal1, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::ATTACK_HEAVY: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            if (!hasWeapon) {
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            } else {
                RunMove(weaponMoves.Normal2, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::SPECIAL_1: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            if (!hasWeapon) {
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            } else {
                RunMove(weaponMoves.Special1, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::SPECIAL_2: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            if (!hasWeapon) {
                RunMove(moveSet.Standing, 0.0f, 0.0f);
            } else {
                RunMove(weaponMoves.Special2, 0.0f, 0.0f);
            }
            ClampToScreen(screenWidth, screenHeight);
            break;
        }

        case AIAction::BLOCK:
        case AIAction::IDLE:
        default: {
            moveDir = { 0.0f, 0.0f };
            FaceTarget(targetPos);
            RunMove(moveSet.Standing, 0.0f, 0.0f);
            ClampToScreen(screenWidth, screenHeight);
            break;
        }
    }
}

void EnemyAI::EquipWeapon(float duration) {
    hasWeapon = true;
    weaponTimer = (duration > 0.0f) ? duration : 15.0f;
}

void EnemyAI::DrawEnemy() const {
    if (cpuCombat.GetCurrentMove() != nullptr) {
        const_cast<CombatManager&>(cpuCombat).ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, false, false, true);
    }
}

void EnemyAI::UnequipWeapon() {
    hasWeapon = false;
    weaponTimer = 0.0f;
    comboStage = 0;
    attackHitApplied = false;
    attackHitbox.SetActive(false);

    if (currentAction == AIAction::ATTACK_LIGHT ||
        currentAction == AIAction::ATTACK_HEAVY ||
        currentAction == AIAction::SPECIAL_1 ||
        currentAction == AIAction::SPECIAL_2) {
        currentAction = AIAction::IDLE;
        actionDurationTimer = 0.0f;
        cpuCombat.ExecuteMove(depthSwapStart, depthSwapEnd, flipX, rotation, true);
        ResetVisualOffsets();
        cpuCombat.SetCurrentMove(moveSet.Standing);
    }
}

void EnemyAI::TakeDamage(float amount) {
    float finalDamage = amount * damageMultiplier;
    health -= finalDamage;
    if (health < 0.0f) health = 0.0f;
}