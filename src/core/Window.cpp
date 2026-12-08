#include <stdexcept>

#include "core/Console.h"
#include "core/Window.h"

// ==============================
// Constructor y destructor
// ==============================
Window::Window(int width, int height, const std::string& title, bool fullscreen)
    : width_(width), height_(height), title_(title), fullscreen_(fullscreen) {}

Window::~Window() {
    if (window_)
        glfwDestroyWindow(window_);
    if (glfwInitialized_)
        glfwTerminate();
}

// ==============================
// Inicialización
// ==============================
void Window::initialize() {
    if (glfwInitialized_)
        throw std::runtime_error("[Window] GLFW ya fue inicializado.");

    glfwSetErrorCallback(glfwErrorCallback);

    if (!glfwInit())
        throw std::runtime_error("[Window] No se pudo inicializar GLFW.");
    glfwInitialized_ = true;

    // Versión de OpenGL 3.3 con Core Profile
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWmonitor* monitor = fullscreen_ ? glfwGetPrimaryMonitor() : nullptr;
    if (fullscreen_ && !monitor) throw std::runtime_error("[Window] No hay monitor principal.");
    if (fullscreen_) glfwWindowHint(GLFW_REFRESH_RATE, 60);
    window_ = glfwCreateWindow(width_, height_, title_.c_str(), monitor, nullptr);
    if (!window_)
        throw std::runtime_error("[Window] No se pudo crear la ventana.");

    // Contexto de OpenGL y callback de cambio de tamaño
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);
    glfwSetWindowUserPointer(window_, this);
    glfwSetFramebufferSizeCallback(window_, framebufferSizeCallback);

    // GLAD obtiene las funciones del controlador después de activar el contexto.
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        throw std::runtime_error("[Window] No se pudo cargar GLAD.");
    }

    GLint colorEncoding = GL_LINEAR;
    glGetFramebufferAttachmentParameteriv(
        GL_FRAMEBUFFER,
        GL_BACK_LEFT,
        GL_FRAMEBUFFER_ATTACHMENT_COLOR_ENCODING,
        &colorEncoding);

    if (colorEncoding != GL_SRGB) {
        throw std::runtime_error(
            "[Window] El framebuffer creado no admite sRGB.");
    }

    // El framebuffer se mide en píxeles y puede diferir del tamaño lógico de la ventana
    // por el escalado de pantalla; sus dimensiones gobiernan viewport y proyección.
    glfwGetFramebufferSize(window_, &framebufferWidth_, &framebufferHeight_);
    glViewport(0, 0, framebufferWidth_, framebufferHeight_);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    printSystemInfo();
}

// ==============================
// Presentación y procesamiento de eventos
// ==============================
void Window::swapBuffers() {
    if (!window_)
        throw std::runtime_error("[Window] La ventana no ha sido inicializada.");

    glfwSwapBuffers(window_);
}

void Window::pollEvents() {
    if (!window_)
        throw std::runtime_error("[Window] La ventana no ha sido inicializada.");

    glfwPollEvents();
}

void Window::clear(float r, float g, float b, float a) {
    if (!window_)
        throw std::runtime_error("[Window] La ventana no ha sido inicializada.");

    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

// ==============================
// Información del sistema
// ==============================
void Window::printSystemInfo() {
    const char* versionStr = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    const char* rendererStr = reinterpret_cast<const char*>(glGetString(GL_RENDERER));

    std::string version = versionStr ? versionStr : "Desconocido";
    std::string gpu = rendererStr ? rendererStr : "Desconocido";

    version = version.substr(0, version.find(' '));

    Console::begin("INFORMACIÓN DEL SISTEMA", "i");
    Console::field("Aplicación", title_);
    Console::field("Resolución de render", std::to_string(framebufferWidth_) + " x " +
                   std::to_string(framebufferHeight_) + " pixeles");
    Console::field("API gráfica", "OpenGL " + version);
    Console::field("Tarjeta gráfica", gpu);
    Console::end();
}

// ==============================
// Callbacks y eventos
// ==============================
void Window::glfwErrorCallback(int code, const char* description) {
    Console::error("GLFW", "Código " + std::to_string(code) + " | " + (description ? description : "Sin descripción"));
}

void Window::framebufferSizeCallback(GLFWwindow* window, GLint width, GLint height) {
    // El user pointer conecta el callback de GLFW con la instancia propietaria.
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self) {
        self->framebufferWidth_ = width;
        self->framebufferHeight_ = height;
    }
    glViewport(0, 0, width, height);
}

// ==============================
// Consulta y solicitud de cierre
// ==============================
bool Window::shouldClose() const {
    if (!window_)
        throw std::runtime_error("[Window] La ventana no ha sido inicializada.");

    return glfwWindowShouldClose(window_);
}

void Window::close() {
    if (!window_)
        throw std::runtime_error("[Window] La ventana no ha sido inicializada.");
    glfwSetWindowShouldClose(window_, GLFW_TRUE);
}
