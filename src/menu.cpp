#include <iostream>
#include "raylib.h"
#include "menu.hpp"

namespace
{
    void DibujarBotonCentrado(Rectangle rect, const char* texto, int fontSize, Vector2 mousePos,
                              Color grisOscuro, Color grisHover, Color grisMetal,
                              Color colorBordeHover, Color colorTexto,
                              bool seleccionado = false)
    {
        bool hover = CheckCollisionPointRec(mousePos, rect);
        Color colorFondo = seleccionado ? (Color){72, 68, 36, 255} : (hover ? grisHover : grisOscuro);
        Color colorBorde = (seleccionado || hover) ? colorBordeHover : grisMetal;

        DrawRectangleRec(rect, colorFondo);
        DrawRectangleLines(
            static_cast<int>(rect.x),
            static_cast<int>(rect.y),
            static_cast<int>(rect.width),
            static_cast<int>(rect.height),
            colorBorde
        );

        int anchoTexto = MeasureText(texto, fontSize);
        int posX = static_cast<int>(rect.x + (rect.width - anchoTexto) * 0.5f);
        int posY = static_cast<int>(rect.y + (rect.height - fontSize) * 0.5f);

        DrawText(texto, posX, posY, fontSize, colorTexto);
    }

    bool PuntoEnRect(Vector2 p, Rectangle r)
    {
        return (p.x >= r.x && p.x <= r.x + r.width &&
                p.y >= r.y && p.y <= r.y + r.height);
    }
} // namespace

void ActualizarMenu(GameScreen *currentScreen, int *selectedDifficulty, bool *esDosJugadores) {
    if (currentScreen == nullptr || selectedDifficulty == nullptr || esDosJugadores == nullptr) return;

    Vector2 mousePos = GetMousePosition();
    static bool clickBloqueado = false;
    static bool jugarHabilitadoModo = false;
    static bool jugarHabilitadoDificultad = false;

    if (*currentScreen != SCREEN_MODE_SELECT) {
        jugarHabilitadoModo = false;
    }
    if (*currentScreen != SCREEN_DIFFICULTY_SELECT) {
        jugarHabilitadoDificultad = false;
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        if (!clickBloqueado) {
            clickBloqueado = true;

            switch (*currentScreen) {
                case SCREEN_MAIN_MENU:
                    // Botón Jugar (600, 440, 400, 80)
                    if (mousePos.x >= 600 && mousePos.x <= 1000 && mousePos.y >= 440 && mousePos.y <= 520) {
                        jugarHabilitadoModo = false;
                        *currentScreen = SCREEN_MODE_SELECT;
                    }
                    // Botón Instrucciones (600, 560, 400, 80)
                    else if (mousePos.x >= 600 && mousePos.x <= 1000 && mousePos.y >= 560 && mousePos.y <= 640) {
                        *currentScreen = SCREEN_INSTRUCTIONS;
                    }
                    break;

                case SCREEN_MODE_SELECT: {
                    Rectangle btnModo1 = {600, 360, 400, 80};
                    Rectangle btnModo2 = {600, 480, 400, 80};
                    Rectangle btnVolver = {100, 800, 160, 60};
                    Rectangle btnJugar = {1340, 800, 160, 60};

                    if (PuntoEnRect(mousePos, btnModo1)) {
                        *esDosJugadores = false;
                        jugarHabilitadoModo = false;
                        jugarHabilitadoDificultad = false;
                        *currentScreen = SCREEN_DIFFICULTY_SELECT;
                    }
                    else if (PuntoEnRect(mousePos, btnModo2)) {
                        *esDosJugadores = true;
                        jugarHabilitadoModo = true;
                    }
                    else if (jugarHabilitadoModo && *esDosJugadores && PuntoEnRect(mousePos, btnJugar)) {
                        jugarHabilitadoModo = false;
                        *currentScreen = SCREEN_LOADING;
                    }
                    else if (PuntoEnRect(mousePos, btnVolver)) {
                        jugarHabilitadoModo = false;
                        *currentScreen = SCREEN_MAIN_MENU;
                    }
                    break;
                }

                case SCREEN_DIFFICULTY_SELECT: {
                    Rectangle btnFacil = {600, 320, 400, 80};
                    Rectangle btnMedio = {600, 440, 400, 80};
                    Rectangle btnDificil = {600, 560, 400, 80};
                    Rectangle btnVolver = {100, 800, 160, 60};
                    Rectangle btnJugar = {1340, 800, 160, 60};

                    if (PuntoEnRect(mousePos, btnFacil)) {
                        *esDosJugadores = false;
                        *selectedDifficulty = 0;
                        jugarHabilitadoDificultad = true;
                    }
                    else if (PuntoEnRect(mousePos, btnMedio)) {
                        *esDosJugadores = false;
                        *selectedDifficulty = 1;
                        jugarHabilitadoDificultad = true;
                    }
                    else if (PuntoEnRect(mousePos, btnDificil)) {
                        *esDosJugadores = false;
                        *selectedDifficulty = 2;
                        jugarHabilitadoDificultad = true;
                    }
                    else if (jugarHabilitadoDificultad && PuntoEnRect(mousePos, btnJugar)) {
                        jugarHabilitadoDificultad = false;
                        *currentScreen = SCREEN_LOADING;
                    }
                    else if (PuntoEnRect(mousePos, btnVolver)) {
                        jugarHabilitadoDificultad = false;
                        jugarHabilitadoModo = false;
                        *currentScreen = SCREEN_MODE_SELECT;
                    }
                    break;
                }

                case SCREEN_INSTRUCTIONS:
                    if (mousePos.x >= 100 && mousePos.x <= 260 && mousePos.y >= 800 && mousePos.y <= 860) {
                        *currentScreen = SCREEN_MAIN_MENU;
                    }
                    break;

                default:
                    break;
            }
        }
    }
    else {
        clickBloqueado = false;
    }
}

void DibujarMenu(GameScreen currentScreen, int selectedDifficulty, bool esDosJugadores) {
    const int screenWidth = 1600;
    const int screenHeight = 900;

    static bool activoModo2P = false;
    static bool activoDificultad = false;

    if (currentScreen != SCREEN_MODE_SELECT) {
        activoModo2P = false;
    }
    if (currentScreen != SCREEN_DIFFICULTY_SELECT) {
        activoDificultad = false;
    }

    BeginDrawing();
    ClearBackground((Color){15, 15, 18, 255});

    Vector2 mousePos = GetMousePosition();

    Color grisMetal = (Color){180, 180, 190, 255};
    Color grisOscuro = (Color){40, 40, 45, 255};
    Color grisHover = (Color){65, 65, 75, 255};
    Color grisBloqueado = (Color){28, 28, 32, 255};
    Color bordeBloqueado = (Color){80, 80, 88, 255};
    Color textoBloqueado = (Color){115, 115, 125, 255};
    Color amarilloEspada = (Color){245, 220, 40, 255};
    Color textoClaro = (Color){230, 230, 235, 255};

    switch (currentScreen) {
        case SCREEN_MAIN_MENU: {
            int fontSize = 92;
            int posY = 220;

            DrawText("ARENA FIGHTER 2D", screenWidth / 2 - MeasureText("ARENA FIGHTER 2D", fontSize) / 2 + 4, posY + 4, fontSize, BLACK);
            DrawText("ARENA FIGHTER 2D", screenWidth / 2 - MeasureText("ARENA FIGHTER 2D", fontSize) / 2, posY, fontSize, amarilloEspada);

            Rectangle btnJugar = {600, 440, 400, 80};
            bool hoverJugar = CheckCollisionPointRec(mousePos, btnJugar);
            DrawRectangleRec(btnJugar, hoverJugar ? grisHover : grisOscuro);
            DrawRectangleLines((int)btnJugar.x, (int)btnJugar.y, (int)btnJugar.width, (int)btnJugar.height, hoverJugar ? amarilloEspada : grisMetal);
            DrawText("Jugar", screenWidth / 2 - MeasureText("Jugar", 32) / 2, 464, 32, textoClaro);

            Rectangle btnInstrucciones = {600, 560, 400, 80};
            bool hoverInstrucciones = CheckCollisionPointRec(mousePos, btnInstrucciones);
            DrawRectangleRec(btnInstrucciones, hoverInstrucciones ? grisHover : grisOscuro);
            DrawRectangleLines((int)btnInstrucciones.x, (int)btnInstrucciones.y, (int)btnInstrucciones.width, (int)btnInstrucciones.height, hoverInstrucciones ? amarilloEspada : grisMetal);
            DrawText("Instrucciones", screenWidth / 2 - MeasureText("Instrucciones", 32) / 2, 584, 32, textoClaro);
            break;
        }

        case SCREEN_MODE_SELECT: {
            Rectangle btnModo1 = {600, 360, 400, 80};
            Rectangle btnModo2 = {600, 480, 400, 80};
            Rectangle btnJugar = {1340, 800, 160, 60};

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && PuntoEnRect(mousePos, btnModo2)) {
                activoModo2P = true;
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && PuntoEnRect(mousePos, btnModo1)) {
                activoModo2P = false;
            }

            bool jugarActivo = (activoModo2P && esDosJugadores);

            DrawText("SELECCIONA MODO", screenWidth / 2 - MeasureText("SELECCIONA MODO", 44) / 2, 160, 44, amarilloEspada);

            DibujarBotonCentrado(btnModo1, "1 Jugador (vs Bot)", 28, mousePos,
                                 grisOscuro, grisHover, grisMetal, amarilloEspada, textoClaro, false);

            DibujarBotonCentrado(btnModo2, "2 Jugadores (Local)", 28, mousePos,
                                 grisOscuro, grisHover, grisMetal, amarilloEspada, textoClaro, jugarActivo);

            DibujarBotonCentrado({100, 800, 160, 60}, "Volver", 22, mousePos,
                                 grisOscuro, grisHover, grisMetal, amarilloEspada, textoClaro);

            if (jugarActivo) {
                DibujarBotonCentrado(btnJugar, "Jugar", 22, mousePos,
                                     grisOscuro, grisHover, grisMetal, amarilloEspada, amarilloEspada, true);
            } else {
                DibujarBotonCentrado(btnJugar, "Jugar", 22, {-100.0f, -100.0f},
                                     grisBloqueado, grisBloqueado, bordeBloqueado, bordeBloqueado, textoBloqueado, false);
            }
            break;
        }

        case SCREEN_DIFFICULTY_SELECT: {
            Rectangle btnFacil = {600, 320, 400, 80};
            Rectangle btnMedio = {600, 440, 400, 80};
            Rectangle btnDificil = {600, 560, 400, 80};
            Rectangle btnJugar = {1340, 800, 160, 60};

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                (PuntoEnRect(mousePos, btnFacil) || PuntoEnRect(mousePos, btnMedio) || PuntoEnRect(mousePos, btnDificil))) {
                activoDificultad = true;
            }

            DrawText("ELIGE LA DIFICULTAD", screenWidth / 2 - MeasureText("ELIGE LA DIFICULTAD", 40) / 2, 160, 40, amarilloEspada);

            DibujarBotonCentrado(btnFacil, "Facil", 28, mousePos,
                                 grisOscuro, grisHover, grisMetal, amarilloEspada, textoClaro,
                                 activoDificultad && selectedDifficulty == 0);

            DibujarBotonCentrado(btnMedio, "Medio", 28, mousePos,
                                 grisOscuro, grisHover, grisMetal, amarilloEspada, textoClaro,
                                 activoDificultad && selectedDifficulty == 1);

            DibujarBotonCentrado(btnDificil, "Dificil", 28, mousePos,
                                 grisOscuro, grisHover, grisMetal, amarilloEspada, textoClaro,
                                 activoDificultad && selectedDifficulty == 2);

            DibujarBotonCentrado({100, 800, 160, 60}, "Volver", 22, mousePos,
                                 grisOscuro, grisHover, grisMetal, amarilloEspada, textoClaro);

            if (activoDificultad) {
                DibujarBotonCentrado(btnJugar, "Jugar", 22, mousePos,
                                     grisOscuro, grisHover, grisMetal, amarilloEspada, amarilloEspada, true);
            } else {
                DibujarBotonCentrado(btnJugar, "Jugar", 22, {-100.0f, -100.0f},
                                     grisBloqueado, grisBloqueado, bordeBloqueado, bordeBloqueado, textoBloqueado, false);
            }
            break;
        }

        case SCREEN_INSTRUCTIONS: {
            DrawText("INSTRUCCIONES", screenWidth / 2 - MeasureText("INSTRUCCIONES", 40) / 2, 65, 40, amarilloEspada);

            int startX = 70;
            int startY = 155;
            int spacing = 45;
            int fontSizeText = 20;

            DrawText("- P1: Movimiento -> flechas | U -> ataque con arma | I -> golpe básico | O -> backward (deslizado) | P -> cambio de arma.", startX, startY, fontSizeText, textoClaro);
            DrawText("- P2 (2P): Movimiento -> WASD | F -> ataque con arma | G -> golpe básico | H -> backward (deslizado) | J -> cambio de arma.", startX, startY + spacing, fontSizeText, textoClaro);
            DrawText("- Combos Especiales (P1/ESPADA): RotaryCut = Presiona 'U' dos veces seguidas | CrimsonOrbit = ->, Abajo, -> + U | NeonBurst = ->, <-, -> + U.", startX, startY + spacing * 2, fontSizeText, textoClaro);
            DrawText("- Combos Especiales (P1/LANZA): Special1 = ->, <-, -> + U | Special2 = ->, Abajo, -> + U.", startX, startY + spacing * 3, fontSizeText, textoClaro);
            DrawText("- Combos Especiales (P2/ESPADA): RotaryCut = Presiona 'F' dos veces seguidas | CrimsonOrbit = D, S, D + F | NeonBurst = D, A, D + F.", startX, startY + spacing * 4, fontSizeText, textoClaro);
            DrawText("- Combos Especiales (P2/LANZA): Special1 = D, A, D + F | Special2 = D, S, D + F.", startX, startY + spacing * 5, fontSizeText, textoClaro);
            DrawText("- Direccion: Si miras a la izquierda, invierte izquierda y derecha en los combos.", startX, startY + spacing * 6, fontSizeText, textoClaro);
            DrawText("- Encadenamiento: Golpea con tu arma y enlaza basicos con  o Special 2.", startX, startY + spacing * 7, fontSizeText, textoClaro);
            DrawText("- Armas: Aparecen aleatoriamente en la arena y tienen duracion limitada.", startX, startY + spacing * 8, fontSizeText, textoClaro);
            DrawText("- Presiona SPACE para pausar la partida durante el combate.", startX, startY + spacing * 9, fontSizeText, textoClaro);
            DrawText("- Objetivo: Reduce la barra de vida de tu oponente a cero para ganar.", startX, startY + spacing * 10, fontSizeText, textoClaro);

            DibujarBotonCentrado({100, 800, 160, 60}, "Volver", 22, mousePos,
                                 grisOscuro, grisHover, grisMetal, amarilloEspada, textoClaro);
            break;
        }

        default:
            break;
    }

    EndDrawing();
}