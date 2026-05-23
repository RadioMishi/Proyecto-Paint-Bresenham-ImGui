#include <GLFW/glfw3.h>
#include <vector>
#include <cmath>
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_glfw.h"
#include "imgui/backends/imgui_impl_opengl3.h"

// ESTRUCTURAS
struct Color { float r, g, b; };
struct Punto { int x, y; };
struct LineaObjeto { Punto inicio, fin; Color c; };
struct CirculoObjeto { Punto centro; int radio; Color c; };

// VARIABLES GLOBALES Y VECTORES
const int ANCHO = 800; const int ALTO = 600;
std::vector<LineaObjeto> lineasGuardadas;
std::vector<CirculoObjeto> circulosGuardados;
Color colorActual = { 0.0f, 0.0f, 0.0f };
enum ModoDibujo { LINEA, CIRCULO };
ModoDibujo modoActual = LINEA;
Punto puntoInicio; Punto puntoActual; bool dibujando = false;

// DIBUJAR PIXEL
void dibujarPixel(int x, int y, Color c) {
    glColor3f(c.r, c.g, c.b);
    glBegin(GL_POINTS);
    glVertex2i(x, y);
    glEnd();
}

// BRESENHAM LINEA
void bresenhamLinea(int x0, int y0, int x1, int y1, Color c) {
    int dx = abs(x1 - x0); int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1; int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    while (true) {
        dibujarPixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

// BRESENHAM CIRCULO
void dibujarSimetriaCirculo(int xc, int yc, int x, int y, Color c) {
    dibujarPixel(xc + x, yc + y, c); dibujarPixel(xc - x, yc + y, c);
    dibujarPixel(xc + x, yc - y, c); dibujarPixel(xc - x, yc - y, c);
    dibujarPixel(xc + y, yc + x, c); dibujarPixel(xc - y, yc + x, c);
    dibujarPixel(xc + y, yc - x, c); dibujarPixel(xc - y, yc - x, c);
}
void bresenhamCirculo(int xc, int yc, int radio, Color c) {
    int x = 0; int y = radio;
    int d = 3 - 2 * radio;
    while (y >= x) {
        dibujarSimetriaCirculo(xc, yc, x, y, c);
        x++;
        if (d > 0) { y--; d = d + 4 * (x - y) + 10; }
        else { d = d + 4 * x + 6; }
    }
}

// MOUSE
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (ImGui::GetIO().WantCaptureMouse) return;
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);
    int x = (int)xpos; int y = (int)ypos;
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        puntoInicio = { x, y }; puntoActual = { x, y }; dibujando = true;
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE) {
        if (modoActual == LINEA) {
            lineasGuardadas.push_back({ puntoInicio, {x, y}, colorActual });
        }
        else if (modoActual == CIRCULO) {
            int radio = (int)sqrt(pow(x - puntoInicio.x, 2) + pow(y - puntoInicio.y, 2));
            circulosGuardados.push_back({ puntoInicio, radio, colorActual });
        }
        dibujando = false;
    }
}
void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    if (dibujando) { puntoActual.x = (int)xpos; puntoActual.y = (int)ypos; }
}

// MAIN
int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);
    GLFWwindow* window = glfwCreateWindow(ANCHO, ALTO, "Proyecto Bresenham + ImGui", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0, ANCHO, ALTO, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glPointSize(2.0f);

    IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplGlfw_NewFrame(); ImGui::NewFrame();

        ImGui::Begin("Herramientas");
        ImGui::Text("Algoritmo Bresenham");
        if (ImGui::Button("Modo Linea")) modoActual = LINEA;
        if (ImGui::Button("Modo Circulo")) modoActual = CIRCULO;
        ImGui::ColorEdit3("Color", (float*)&colorActual);
        if (ImGui::Button("Limpiar Pantalla")) { lineasGuardadas.clear(); circulosGuardados.clear(); }
        ImGui::Separator(); ImGui::Text("Click izquierdo para dibujar");
        ImGui::End();

        glClearColor(1, 1, 1, 1); glClear(GL_COLOR_BUFFER_BIT);
        for (auto& l : lineasGuardadas) bresenhamLinea(l.inicio.x, l.inicio.y, l.fin.x, l.fin.y, l.c);
        for (auto& c : circulosGuardados) bresenhamCirculo(c.centro.x, c.centro.y, c.radio, c.c);

        if (dibujando) {
            if (modoActual == LINEA) bresenhamLinea(puntoInicio.x, puntoInicio.y, puntoActual.x, puntoActual.y, colorActual);
            else if (modoActual == CIRCULO) {
                int radio = (int)sqrt(pow(puntoActual.x - puntoInicio.x, 2) + pow(puntoActual.y - puntoInicio.y, 2));
                bresenhamCirculo(puntoInicio.x, puntoInicio.y, radio, colorActual);
            }
        }
        ImGui::Render(); ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }
    ImGui_ImplOpenGL3_Shutdown(); ImGui_ImplGlfw_Shutdown(); ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}