#pragma once
// Rutas relativas a assets/.
namespace GameAssets {

    // Fuentes.
    inline constexpr const char* TitleFont = "fonts/Achafont.ttf";
    inline constexpr const char* Font = "fonts/PentaGrams Malefissent.ttf";
    inline constexpr const char* NumericFont = "fonts/DejaVuSans.ttf";

    // Fondo compartido por todas las pantallas.
    inline constexpr const char* Background = "ui/mainmenu_background.png";

    // Iconos del HUD.
    inline constexpr const char* Health = "ui/HeartFull.png";
    inline constexpr const char* Object = "ui/Backpack.png";

    // Audio.
    inline constexpr const char* MenuMusic = "audio/menu_music.wav";
    inline constexpr const char* GameMusic = "audio/game_music.wav";
    inline constexpr const char* EnemyFoundSound = "audio/enemy_sound.wav";
    inline constexpr const char* PlayerHitSound = "audio/hit_sound.wav";
    inline constexpr const char* ObjectOpenSound = "audio/object_sound.wav";

    // Valores iniciales de la partida.
    inline constexpr int InitialHealth = 5;
    inline constexpr int MaxObjects = 4;
}
