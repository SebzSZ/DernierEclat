#pragma once
// Rutas relativas a assets/.
namespace GameAssets {

    // Fuentes.
    inline constexpr const char* TitleFont = "fonts/Achafont.ttf";
    inline constexpr const char* Font = "fonts/PentaGrams Malefissent.ttf";
    inline constexpr const char* NumericFont = "fonts/DejaVuSans.ttf";

    // Pantallas del menú e introducción.
    inline constexpr const char* Menu = "ui/mainmenu_background.png";
    inline constexpr const char* Intro1 = "ui/mainmenu_background.png";
    inline constexpr const char* Intro2 = "ui/mainmenu_background.png";

    // Pantallas de resultado e iconos del HUD.
    inline constexpr const char* Victory = "ui/victory.png";
    inline constexpr const char* Defeat = "ui/defeat.png";
    inline constexpr const char* Health = "ui/health.png";
    inline constexpr const char* Object = "ui/object.png";

    // Valores iniciales de la partida.
    inline constexpr int InitialHealth = 5;
    inline constexpr int MaxObjects = 4;
}
