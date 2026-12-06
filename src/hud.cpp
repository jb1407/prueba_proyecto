#include "hud.hpp"
#include <algorithm>
#include <cmath>

namespace {
float Clamp01(float val) {
    if (val < 0.0f) return 0.0f;
    if (val > 1.0f) return 1.0f;
    return val;
}

Color GetHealthBarColor(float pct) {
    if (pct >= 1.0f) return DARKGREEN;
    if (pct >= 0.75f) return LIME;
    if (pct >= 0.50f) return YELLOW;
    if (pct >= 0.25f) return ORANGE;
    if (pct > 0.10f)  return RED;
    return MAROON;
}

void DrawSegmentedHealthBar(Rectangle rect, float hp, float maxHp) {
    DrawRectangleRec(rect, Fade(BLACK, 0.65f));

    float pct = (maxHp > 0.0f) ? Clamp01(hp / maxHp) : 0.0f;
    Color fillColor = GetHealthBarColor(pct);
    DrawRectangleRec({ rect.x, rect.y, rect.width * pct, rect.height }, fillColor);

    DrawRectangleLinesEx(rect, 2.0f, WHITE);
}

void DrawWeaponSlotBox(Rectangle box, const char* slotTag, Texture2D icon, bool hasItem, bool isInUse, Font font) {
    float thickness = isInUse ? 4.0f : 1.8f;
    Color borderColor = isInUse ? GOLD : (hasItem ? WHITE : LIGHTGRAY);
    Color bgColor = isInUse ? Fade(GOLD, 0.16f) : Fade(BLACK, 0.65f);

    DrawRectangleRec(box, bgColor);

    if (hasItem && icon.id != 0) {
        float pad = 6.0f;
        float maxW = box.width - pad * 2.0f;
        float maxH = box.height - pad * 2.0f;
        float imgW = static_cast<float>(icon.width);
        float imgH = static_cast<float>(icon.height);
        float scale = std::min(maxW / imgW, maxH / imgH);

        float drawW = imgW * scale;
        float drawH = imgH * scale;

        Rectangle src{ 0.0f, 0.0f, imgW, imgH };
        Rectangle dst{ box.x + box.width * 0.5f, box.y + box.height * 0.5f, drawW, drawH };
        DrawTexturePro(icon, src, dst, { drawW * 0.5f, drawH * 0.5f }, -35.0f, WHITE);
    } else {
        DrawTextEx(font, slotTag, { box.x + 6.0f, box.y + box.height * 0.5f - 7.0f }, 13.0f, 1.0f, GRAY);
    }

    DrawRectangleLinesEx(box, thickness, borderColor);
}

void DrawFighterPanel(int screenWidth, const FighterHUDState& fighter, bool alignRight, Font font) {
    const float marginX = 28.0f;
    const float marginY = 24.0f;
    const float panelWidth = screenWidth * 0.34f;

    const float labelHeight = 24.0f;
    const float hpBarHeight = 20.0f;
    const float hpGap = 5.0f;
    const float lowerGap = 10.0f;

    const float slotW = 64.0f;
    const float slotH = 50.0f;
    const float slotGap = 8.0f;
    const float energyHeight = 10.0f;
    const int hpSegments = 8;

    float baseX = alignRight ? (static_cast<float>(screenWidth) - marginX - panelWidth) : marginX;
    float y = marginY;

    // 1. Etiqueta superior (PLAYER / ENEMY)
    Vector2 labelPos = alignRight
        ? Vector2{ baseX + panelWidth - 110.0f, y }
        : Vector2{ baseX, y };
    DrawTextEx(font, fighter.label ? fighter.label : "PLAYER", labelPos, 22.0f, 2.0f, WHITE);
    y += labelHeight + 6.0f;

    // 2. Dos barras de vida grandes segmentadas (cada barra evalúa su propio color)
    float halfMaxHp = (fighter.maxHealth > 0.0f) ? (fighter.maxHealth * 0.5f) : 50.0f;
    float topBarHp = std::min(fighter.health, halfMaxHp);
    float bottomBarHp = std::max(0.0f, fighter.health - halfMaxHp);

    Rectangle topHpRect{ baseX, y, panelWidth, hpBarHeight };
    Rectangle botHpRect{ baseX, y + hpBarHeight + hpGap, panelWidth, hpBarHeight };

    DrawSegmentedHealthBar(topHpRect, topBarHp, halfMaxHp);
    DrawSegmentedHealthBar(botHpRect, bottomBarHp, halfMaxHp);

    y += (hpBarHeight * 2.0f) + hpGap + lowerGap;

    // 3. Cajas Weapon 1 / Weapon 2 + barra fina de energía
    float ePct = (fighter.maxEnergy > 0.0f) ? Clamp01(fighter.energy / fighter.maxEnergy) : 0.0f;
    bool isUltimateReady = (ePct >= 1.0f);

    Color energyColor = RED;
    if (isUltimateReady) {
        energyColor = SKYBLUE;
    } else if (ePct >= 0.75f) {
        energyColor = GREEN;
    } else if (ePct >= 0.50f) {
        energyColor = YELLOW;
    } else if (ePct >= 0.25f) {
        energyColor = ORANGE;
    }

    float finalH = isUltimateReady ? (energyHeight + 6.0f) : energyHeight;
    float finalY = y + (slotH - finalH) * 0.5f;
    float rightEdge = baseX + panelWidth;

    if (!alignRight) {
        // Izquierda: [W1] [W2]  -->  [=== Barra energía crece hacia la derecha ===]
        Rectangle w1Box{ baseX, y, slotW, slotH };
        Rectangle w2Box{ baseX + slotW + slotGap, y, slotW, slotH };

        bool w1Active = fighter.hasWeapon && (fighter.activeWeaponSlot == 1);
        bool w2Active = fighter.hasWeapon && (fighter.activeWeaponSlot == 2);

        DrawWeaponSlotBox(w1Box, "W1", fighter.weapon1Icon, fighter.hasWeapon && fighter.activeWeaponSlot == 1, w1Active, font);
        DrawWeaponSlotBox(w2Box, "W2", fighter.weapon2Icon, fighter.hasWeapon && fighter.activeWeaponSlot == 2, w2Active, font);

        float startX = w2Box.x + w2Box.width + 12.0f;
        float baseW = std::max(40.0f, rightEdge - startX);
        float finalW = isUltimateReady ? (baseW + 10.0f) : baseW;

        DrawRectangleRec({ startX, finalY, finalW, finalH }, Fade(BLACK, 0.75f));
        DrawRectangleRec({ startX, finalY, finalW * ePct, finalH }, energyColor);
        DrawRectangleLinesEx({ startX, finalY, finalW, finalH }, isUltimateReady ? 2.5f : 1.5f, isUltimateReady ? SKYBLUE : WHITE);
    } else {
        // Derecha (simétrico): [=== Barra energía ===]  <--  [W1] [W2]
        Rectangle w2Box{ rightEdge - slotW, y, slotW, slotH };
        Rectangle w1Box{ w2Box.x - slotGap - slotW, y, slotW, slotH };

        bool w1Active = fighter.hasWeapon && (fighter.activeWeaponSlot == 1);
        bool w2Active = fighter.hasWeapon && (fighter.activeWeaponSlot == 2);

        DrawWeaponSlotBox(w1Box, "W1", fighter.weapon1Icon, fighter.hasWeapon && fighter.activeWeaponSlot == 1, w1Active, font);
        DrawWeaponSlotBox(w2Box, "W2", fighter.weapon2Icon, fighter.hasWeapon && fighter.activeWeaponSlot == 2, w2Active, font);

        float w1LeftEdge = w1Box.x;
        float baseW = std::max(40.0f, (w1LeftEdge - 12.0f) - baseX);
        float finalW = isUltimateReady ? (baseW + 10.0f) : baseW;
        float finalX = isUltimateReady ? std::max(0.0f, baseX - 10.0f) : baseX;

        DrawRectangleRec({ finalX, finalY, finalW, finalH }, Fade(BLACK, 0.75f));
        DrawRectangleRec({ finalX, finalY, finalW * ePct, finalH }, energyColor);
        DrawRectangleLinesEx({ finalX, finalY, finalW, finalH }, isUltimateReady ? 2.5f : 1.5f, isUltimateReady ? SKYBLUE : WHITE);
    }
}

void DrawCenterRoundClock(int screenWidth, int currentRound, int maxRounds, float roundTimer, Font font) {
    int clampedRound = std::max(1, std::min(currentRound, maxRounds));
    int secondsLeft = std::max(0, static_cast<int>(std::ceil(roundTimer)));

    const char* roundText = TextFormat("ROUND %d", clampedRound);
    const char* timeText = TextFormat("%02d", secondsLeft);

    float roundFontSize = 20.0f;
    float timeFontSize = 64.0f;

    Vector2 roundSize = MeasureTextEx(font, roundText, roundFontSize, 1.5f);
    Vector2 timeSize = MeasureTextEx(font, timeText, timeFontSize, 2.0f);

    float boxW = std::max(150.0f, std::max(roundSize.x, timeSize.x) + 28.0f);
    float boxH = 160.0f;
    float boxX = (static_cast<float>(screenWidth) - boxW) * 0.5f;
    float boxY = 40.0f;

    Rectangle box{ boxX, boxY, boxW, boxH };
    Color timerColor = (secondsLeft <= 10) ? RED : WHITE;
    Color borderColor = (secondsLeft <= 10) ? RED : GOLD;

    DrawRectangleRec(box, Fade(BLACK, 0.75f));
    DrawRectangleLinesEx(box, 3.0f, borderColor);

    float roundX = boxX + (boxW - roundSize.x) * 0.5f;
    float roundY = boxY + 12.0f;
    DrawTextEx(font, roundText, { roundX, roundY }, roundFontSize, 1.5f, GOLD);

    float lowerAreaTop = roundY + roundSize.y;
    float lowerAreaHeight = (boxY + boxH) - lowerAreaTop;
    float timeX = boxX + (boxW - timeSize.x) * 0.5f;
    float timeY = lowerAreaTop + (lowerAreaHeight - timeSize.y) * 0.5f;
    DrawTextEx(font, timeText, { timeX, timeY }, timeFontSize, 2.0f, timerColor);
}

void DrawRemainingWeaponTimer(int screenWidth, int screenHeight, const FighterHUDState& fighter, bool alignRight, Font font) {
    if (!fighter.hasWeapon || fighter.weaponTimer <= 0.0f) return;

    const char* text = TextFormat("Tiempo restante: %.1fs", fighter.weaponTimer);
    float fontSize = 20.0f;
    Vector2 measured = MeasureTextEx(font, text, fontSize, 1.5f);

    float marginX = 28.0f;
    float marginY = 24.0f;
    float x = alignRight
        ? (static_cast<float>(screenWidth) - marginX - measured.x)
        : marginX;
    float y = static_cast<float>(screenHeight) - marginY - measured.y;

    Rectangle pill{ x - 12.0f, y - 6.0f, measured.x + 24.0f, measured.y + 12.0f };
    DrawRectangleRec(pill, Fade(BLACK, 0.75f));
    DrawRectangleLinesEx(pill, 2.0f, GOLD);
    DrawTextEx(font, text, { x, y }, fontSize, 1.5f, YELLOW);
}
} // namespace

void HUD::Draw(
    int screenWidth,
    int screenHeight,
    const FighterHUDState& leftFighter,
    const FighterHUDState& rightFighter,
    Font menuFont,
    int currentRound,
    int maxRounds,
    float roundTimer
) {
    Font fontToUse = (menuFont.texture.id != 0) ? menuFont : GetFontDefault();

    DrawFighterPanel(screenWidth, leftFighter, false, fontToUse);
    DrawFighterPanel(screenWidth, rightFighter, true, fontToUse);
    DrawCenterRoundClock(screenWidth, currentRound, maxRounds, roundTimer, fontToUse);

    DrawRemainingWeaponTimer(screenWidth, screenHeight, leftFighter, false, fontToUse);
    DrawRemainingWeaponTimer(screenWidth, screenHeight, rightFighter, true, fontToUse);
}

void HUD::Draw(
    int screenWidth,
    int screenHeight,
    const FighterHUDState& leftFighter,
    const FighterHUDState& rightFighter,
    Font menuFont
) {
    HUD::Draw(screenWidth, screenHeight, leftFighter, rightFighter, menuFont, 1, 3, 60.0f);
}