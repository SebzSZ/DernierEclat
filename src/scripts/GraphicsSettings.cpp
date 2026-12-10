#include <algorithm>
#include <array>
#include <filesystem>
#include <memory>
#include <string>

#include "components/DirectionalLight.h"
#include "components/PointLight.h"
#include "components/SpotLight.h"
#include "core/Application.h"

namespace {
    class GraphicsSettings final : public Component {
    public:
        GraphicsSettings(Application& app, const std::filesystem::path& fontPath) : app_(app) {

            // Construcción del panel y sus líneas de texto.
            auto& canvas = app.scene().canvas();
            const unsigned char white[] = {255, 255, 255, 255};
            panel_ = &canvas.createImage();
            panel_->texture = std::make_shared<Texture2D>(1, 1, white, TextureColorSpace::Linear);
            panel_->position = {1380, 822};
            panel_->size = {520, 238};
            panel_->color = {0.015f, 0.015f, 0.02f, 0.86f};
            panel_->order = 100;
            auto font = app.fonts().load(fontPath);
            for (std::size_t i = 0; i < lines_.size(); ++i) {
                auto& line = canvas.createText();
                line.font = font;
                line.position = {1400, 837.0f + 36.0f * static_cast<float>(i)};
                line.size = 24;
                line.order = 101;
                lines_[i] = &line;
            }
            show(false);

            // Límite de resolución admitido por el hardware.
            GLint texture = 0, viewport[2]{};
            glGetIntegerv(GL_MAX_TEXTURE_SIZE, &texture);
            glGetIntegerv(GL_MAX_VIEWPORT_DIMS, viewport);
            projectedLimit_ = std::min({texture, viewport[0], viewport[1], 4096});
        }

    private:
        void onStart() override {
            app_.lightingSettings().resolution = std::min(1024, projectedLimit_);
            apply();
            refresh();
        }

        // Visibilidad del panel.
        void show(bool value) {
            open_ = value;
            panel_->visible = value;
            for (auto* line : lines_)
                line->visible = value;
        }

        // Aplicación de opciones; las luces puntuales siempre quedan sin sombras.
        void apply() {
            auto& lighting = app_.lightingSettings();
            lighting.resolution = std::min(lighting.resolution, limit());
            for (const auto& item : app_.scene().objects()) {
                if (auto* light = item->getComponent<DirectionalLight>())
                    light->shadows.enabled = directional_;
                if (auto* light = item->getComponent<PointLight>())
                    light->shadows.enabled = false;
                if (auto* light = item->getComponent<SpotLight>())
                    light->shadows.enabled = spot_;
            }
        }

        // Resoluciones disponibles.
        int limit() const { return projectedLimit_; }

        void nextResolution() {
            auto& resolution = app_.lightingSettings().resolution;
            constexpr std::array<int, 4> options = {512, 1024, 2048, 4096};
            for (int value : options) {
                if (value > resolution && value <= limit()) {
                    resolution = value;
                    return;
                }
            }
            resolution = std::min(options.front(), limit());
        }

        // Actualización de las etiquetas del menú.
        void refresh() {
            const auto state = [](bool on) { return on ? "ON" : "OFF"; };
            const auto& settings = app_.lightingSettings();
            lines_[0]->content = "AJUSTES GRAFICOS - F1 cerrar";
            lines_[1]->content = "F2  Shadow map: " + std::to_string(settings.resolution);
            lines_[2]->content = std::string("F3  Sombra direccional: ") + state(directional_);
            lines_[3]->content = std::string("F5  Sombras spotlight: ") + state(spot_);
            lines_[4]->content = std::string("F6  Filtro PCF: ") + state(settings.filtered);
            lines_[5]->content = "F7  Todas las sombras ON/OFF";
        }

        // Atajos de teclado activos mientras se muestra el panel.
        void onUpdate(float) override {
            auto& input = app_.input();
            if (input.isKeyPressed(GLFW_KEY_F1)) {
                show(!open_);
                if (open_)
                    refresh();
                return;
            }
            if (!open_)
                return;
            bool changed = false;
            if (input.isKeyPressed(GLFW_KEY_F2)) {
                nextResolution();
                changed = true;
            }
            if (input.isKeyPressed(GLFW_KEY_F3)) {
                directional_ = !directional_;
                changed = true;
            }
            if (input.isKeyPressed(GLFW_KEY_F5)) {
                spot_ = !spot_;
                changed = true;
            }
            if (input.isKeyPressed(GLFW_KEY_F6)) {
                auto& filtered = app_.lightingSettings().filtered;
                filtered = !filtered;
                changed = true;
            }
            if (input.isKeyPressed(GLFW_KEY_F7)) {
                const bool next = !(directional_ || spot_);
                directional_ = spot_ = next;
                changed = true;
            }
            if (changed) {
                apply();
                refresh();
            }
        }

        // Estado de la interfaz y opciones gráficas.
        Application& app_;
        UI::Image* panel_ = nullptr;
        std::array<UI::Text*, 6> lines_{};
        int projectedLimit_ = 4096;
        bool open_ = false, directional_ = true, spot_ = true;
    };
}

void attachGraphicsSettings(GameObject& owner, Application& app, const std::filesystem::path& fontPath) {
    owner.addComponent<GraphicsSettings>(app, fontPath);
}
