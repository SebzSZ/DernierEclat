#include "core/Application.h"

int main(int argc, char* argv[]) {
    return Application::launch(argv, argc > 1 ? argv[1] : "MainMenuScene");
}
