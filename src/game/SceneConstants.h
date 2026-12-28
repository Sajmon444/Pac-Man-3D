/**
 * @file SceneConstants.h
 * @brief Stałe konfiguracyjne sceny 3D, Pac-Mana i kamery TPP.
 */

#ifndef SCENE_CONSTANTS_H
#define SCENE_CONSTANTS_H

constexpr float kFloorY = -1.0f;

constexpr float kPacmanStartX = 0.0f;
constexpr float kPacmanStartZ = -4.0f;
constexpr float kPacmanScale = 1.24f;  ///< Skala modelu Pac-Mana dopasowana do korytarzy o szerokości 2.0.
constexpr float kPacmanRadius = 0.95f; ///< Promień kolizji dopasowany do przeskalowanego Pac-Mana.
constexpr float kPacmanSpeed = 8.5f;
constexpr float kTurnSpeedRad = 3.2f;
constexpr float kPacmanJawHingeY = 0.797f;
constexpr float kPacmanMaxMouthAngleRad = 0.42f;
constexpr float kPacmanIdleChompSpeed = 6.0f;
constexpr float kPacmanMoveChompSpeed = 14.0f;

// Kamera zza pleców
constexpr float kDefaultCamYawRad = 0.0f;
constexpr float kDefaultCamPitchDeg = 32.0f;  ///< Domyślny kąt pochylenia kamery w stopniach (łatwy do edycji).
constexpr float kDefaultCamDistance = 5.0f;   ///< Domyślne oddalenie kamery po starcie gry oraz po kliknięciu C.
constexpr float kMinCamDistance = 2.0f;       ///< Minimalne przybliżenie kamery kółkiem myszy.
constexpr float kMaxCamDistance = 12.0f;      ///< Maksymalne oddalenie kamery kółkiem myszy (łatwe do edycji).
constexpr float kCamLookAheadDistance = 2.0f; ///< Przesunięcie punktu patrzenia przed Pac-Mana (więcej pola z przodu).
constexpr float kMazeTopY = 6.75f;            ///< Wysokość powyżej górnej krawędzi ścian labiryntu.

#endif // SCENE_CONSTANTS_H
