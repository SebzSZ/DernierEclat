#pragma once

#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string>

namespace Console {
    // ==============================
    // Bloques de información
    // ==============================
    inline void begin(const std::string& title, const std::string& tag = "i") {
        const std::string line(72, '=');
        std::cout << '\n' << line << "\n[" << tag << "] " << title << '\n' << line << '\n';
    }
    inline void end() { std::cout << std::string(72, '=') << "\n\n"; }
    inline void group(const std::string& title) { std::cout << "\n  [ " << title << " ]\n"; }
    inline void field(const std::string& label, const std::string& value) {
        // Cuenta puntos de código UTF-8 ignorando bytes de continuación. Aproxima
        // la alineación de estas etiquetas; no mide grafemas ni anchura visual general.
        std::size_t columns = 0;
        for (unsigned char c : label)
            if ((c & 0xC0) != 0x80) ++columns;
        const auto padding = columns < 22 ? 22 - columns : 1;
        std::cout << "  > " << label << std::string(padding, ' ') << ": " << value << '\n';
    }

    // ==============================
    // Mensajes durante la ejecución
    // ==============================
    inline void event(const std::string& category, const std::string& message, const std::string& tag = ">") {
        std::cout << "\n[" << tag << "] " << category << " | " << message << '\n';
    }
    inline void error(const std::string& category, const std::string& message) {
        std::cout.flush();
        std::cerr << "[!] " << category << " | " << message << '\n';
    }

    // Formatea con locale propio sin modificar la configuración global de la salida.
    inline std::string number(float value) {
        std::ostringstream text;
        text.imbue(std::locale::classic());
        text << std::fixed << std::setprecision(3) << value;
        return text.str();
    }
}
