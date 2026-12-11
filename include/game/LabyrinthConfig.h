#pragma once

namespace LabyrinthConfig {
    // Escala uniforme del mundo; las coordenadas originales de Unity no cambian.
    inline constexpr float WorldScale = 2.0f;
    static_assert(WorldScale > 0.0f, "WorldScale debe ser positiva");

    // Iluminación y sombras.
    inline constexpr int ShadowResolution = 1024;
    inline constexpr float SunIntensity = 1.0f, SunAmbient = 0.45f;

    // Stamina del jugador.
    inline constexpr int MaxStamina = 100;
    inline constexpr float StaminaDrain = 5.0f;
    inline constexpr float StaminaRecovery = 20.0f;
    inline constexpr float StaminaRecoveryDelay = 1.5f;
    inline constexpr float StaminaResume = 25.0f;

    // Rutas relativas a assets. Los props se buscan por nombre en models/.
    inline constexpr bool UseModels = true;
    inline constexpr bool MirrorMeshX = true;
    inline constexpr const char* PlayerModel = "models/character/Character_Animated.fbx";
    inline constexpr const char* EnemyModel = "models/enemy/Mushroom_Creature_C1.fbx";

    // Escala y orientación de los personajes.
    inline constexpr float PlayerModelScale = 0.004f;
    inline constexpr float EnemyModelScale = 0.0175f;
    inline constexpr float PlayerModelYaw = 180.0f;
    inline constexpr float EnemyModelYaw = 180.0f;

    // Índices de animación.
    inline constexpr unsigned PlayerIdle = 11, PlayerWalk = 10, PlayerRun = 9;
    inline constexpr unsigned EnemyStun = 0, EnemyCooldown = 3, EnemyRun = 8;

    // Velocidades de movimiento.
    inline constexpr float WalkSpeed = 3.0f * WorldScale, RunSpeed = 5.5f * WorldScale;
    inline constexpr float PatrolSpeed = 1.8f * WorldScale, ChaseSpeed = 3.6f * WorldScale,
                           FinalSpeed = 4.6f * WorldScale;

    // Detección y ataque del enemigo.
    inline constexpr float DetectionRange = 7.0f * WorldScale, LoseRange = 11.0f * WorldScale;
    inline constexpr float AttackRange = 1.05f * WorldScale, DamageInterval = 1.5f;

    // Conversión de coordenadas del escenario.
    inline constexpr int MapReflectionAxis = 2; // 2: Z, 0: X, -1: ninguno

    // Cámara en tercera persona.
    inline constexpr float CameraDistance = 1.25f * WorldScale;
    inline constexpr float CameraTargetHeight = 1.1f * WorldScale;
    inline constexpr float CameraPitch = 5.0f;
    inline constexpr float CameraMouseSensitivity = 0.003f;
    inline constexpr float CameraGamepadSensitivity = 2.5f;
    inline constexpr float GamepadStickDeadzone = 0.18f;
    inline constexpr float CameraCollisionRadius = 0.18f * WorldScale;

    // Márgenes de navegación y dimensiones de referencia.
    inline constexpr float EnemyRadius = 0.42f * WorldScale, PlayerRadius = 0.36f * WorldScale;
}
