#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);

// Размеры окна
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Глобальные переменные для управления объектом: позиция, углы, масштаб и плоскость отражения.
glm::vec3 objectPos = glm::vec3(0.0f, 0.0f, 0.0f);
glm::vec3 objectAngles = glm::vec3(0.0f, 0.0f, 0.0f);
glm::vec3 objectScale = glm::vec3(1.0f, 1.0f, 1.0f);
int reflectionPlane = 0; // 0 - нет, 1 - XY, 2 - XZ, 3 - YZ

// Координаты вершин для нашей фигуры (цифра 3)
float vertices[] = {
    // Передняя грань
    -0.2f,  0.5f,  0.1f,
     0.2f,  0.7f,  0.1f,
     0.5f,  0.4f,  0.1f,
     0.3f,  0.1f,  0.1f,
     0.0f,  0.0f,  0.1f,
     0.3f, -0.1f,  0.1f,
     0.5f, -0.4f,  0.1f,
     0.2f, -0.7f,  0.1f,
    -0.2f, -0.5f,  0.1f,
    // Задняя грань
    -0.2f,  0.5f, -0.1f,
     0.2f,  0.7f, -0.1f,
     0.5f,  0.4f, -0.1f,
     0.3f,  0.1f, -0.1f,
     0.0f,  0.0f, -0.1f,
     0.3f, -0.1f, -0.1f,
     0.5f, -0.4f, -0.1f,
     0.2f, -0.7f, -0.1f,
    -0.2f, -0.5f, -0.1f
};

// Индексы, чтобы соединить вершины линиями и получить каркас.
unsigned int indices[] = {
    0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8,
    9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15, 16, 16, 17,
    0, 9, 1, 10, 2, 11, 3, 12, 4, 13, 5, 14, 6, 15, 7, 16, 8, 17
};


// Вершины для отрисовки осей X, Y, Z.
float axisVertices[] = {
    // Ось X (красная)
    0.0f, 0.0f, 0.0f,
    2.0f, 0.0f, 0.0f,
    // Ось Y (зеленая)
    0.0f, 0.0f, 0.0f,
    0.0f, 2.0f, 0.0f,
    // Ось Z (синяя)
    0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 2.0f
};

// Хранилище для 2D-вершин, которые мы посчитаем на CPU.
std::vector<glm::vec2> projectedVertices2D;


// Эта функция - ручная симуляция работы видеокарты.
// Она берет 3D-координаты, применяет к ним все матрицы (модель, вид, проекция)
// и на выходе выдает 2D-координаты, готовые для отрисовки на экране.
void calculateManualProjection(const float* vertices3D, int numVertices, const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection)
{
    projectedVertices2D.clear();
    projectedVertices2D.reserve(numVertices);

    glm::mat4 mvp = projection * view * model;

    for (int i = 0; i < numVertices; ++i) {
        glm::vec4 localPoint(vertices3D[i * 3], vertices3D[i * 3 + 1], vertices3D[i * 3 + 2], 1.0f);

        // Переводим точку в пространство отсечения (clip space)
        glm::vec4 clipSpacePos = mvp * localPoint;

        // Выполняем перспективное деление вручную, чтобы получить NDC (координаты от -1 до 1)
        glm::vec2 ndcPos;
        if (abs(clipSpacePos.w) > 1e-6) { // Проверка на деление на ноль
            ndcPos.x = clipSpacePos.x / clipSpacePos.w;
            ndcPos.y = clipSpacePos.y / clipSpacePos.w;
        }
        else {
            ndcPos = glm::vec2(0.0f);
        }

        // Сохраняем 2D-координаты для отрисовки
        projectedVertices2D.push_back(ndcPos);
    }
}


// Функции для создания матриц трансформаций.
glm::mat4 createProjectionMatrix(float fov, float aspectRatio, float nearPlane, float farPlane) {
    glm::mat4 projection = glm::mat4(0.0f);
    float const tanHalfFovy = tan(fov / 2.0f);
    projection[0][0] = 1.0f / (aspectRatio * tanHalfFovy);
    projection[1][1] = 1.0f / (tanHalfFovy);
    projection[2][2] = -(farPlane + nearPlane) / (farPlane - nearPlane);
    projection[2][3] = -1.0f;
    projection[3][2] = -(2.0f * farPlane * nearPlane) / (farPlane - nearPlane);
    return projection;
}
glm::mat4 createViewMatrix(glm::vec3 eye, glm::vec3 center, glm::vec3 up) {
    glm::vec3 f = glm::normalize(center - eye);
    glm::vec3 s = glm::normalize(glm::cross(f, up));
    glm::vec3 u = glm::cross(s, f);
    glm::mat4 view = glm::mat4(1.0f);
    view[0][0] = s.x; view[1][0] = s.y; view[2][0] = s.z;
    view[0][1] = u.x; view[1][1] = u.y; view[2][1] = u.z;
    view[0][2] = -f.x; view[1][2] = -f.y; view[2][2] = -f.z;
    view[3][0] = -glm::dot(s, eye);
    view[3][1] = -glm::dot(u, eye);
    view[3][2] = glm::dot(f, eye);
    return view;
}
glm::mat4 createTranslationMatrix(glm::vec3 translation) {
    glm::mat4 transMatrix = glm::mat4(1.0f);
    transMatrix[3] = glm::vec4(translation, 1.0f);
    return transMatrix;
}
glm::mat4 createScaleMatrix(glm::vec3 scale) {
    glm::mat4 scaleMatrix = glm::mat4(1.0f);
    scaleMatrix[0][0] = scale.x;
    scaleMatrix[1][1] = scale.y;
    scaleMatrix[2][2] = scale.z;
    return scaleMatrix;
}
glm::mat4 createRotationMatrixX(float angle) {
    glm::mat4 rotMatrix = glm::mat4(1.0f);
    rotMatrix[1][1] = cos(angle);
    rotMatrix[1][2] = sin(angle);
    rotMatrix[2][1] = -sin(angle);
    rotMatrix[2][2] = cos(angle);
    return rotMatrix;
}
glm::mat4 createRotationMatrixY(float angle) {
    glm::mat4 rotMatrix = glm::mat4(1.0f);
    rotMatrix[0][0] = cos(angle);
    rotMatrix[0][2] = -sin(angle);
    rotMatrix[2][0] = sin(angle);
    rotMatrix[2][2] = cos(angle);
    return rotMatrix;
}
glm::mat4 createRotationMatrixZ(float angle) {
    glm::mat4 rotMatrix = glm::mat4(1.0f);
    rotMatrix[0][0] = cos(angle);
    rotMatrix[0][1] = sin(angle);
    rotMatrix[1][0] = -sin(angle);
    rotMatrix[1][1] = cos(angle);
    return rotMatrix;
}


// Шейдеры максимально простые. Вершинный просто принимает 2D-координаты,
// а фрагментный красит все в один цвет. Вся математика уже сделана на CPU.
const char* vertexShaderManualSource = "#version 330 core\n"
"layout (location = 0) in vec2 aPos;\n"
"void main() { gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0); }\0";
const char* fragmentShaderManualSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform vec3 objectColor;\n"
"void main() { FragColor = vec4(objectColor, 1.0); }\n\0";


int main()
{
    // Стандартная инициализация GLFW и GLAD
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Lab 1 | Manual Projection", NULL, NULL);
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    // Компилируем и линкуем нашу простую 2D-шейдерную программу
    unsigned int shaderProgramManual = glCreateProgram();
    unsigned int vertexShaderManual = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vertexShaderManual, 1, &vertexShaderManualSource, NULL); glCompileShader(vertexShaderManual);
    unsigned int fragmentShaderManual = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fragmentShaderManual, 1, &fragmentShaderManualSource, NULL); glCompileShader(fragmentShaderManual);
    glAttachShader(shaderProgramManual, vertexShaderManual); glAttachShader(shaderProgramManual, fragmentShaderManual); glLinkProgram(shaderProgramManual);
    glDeleteShader(vertexShaderManual); glDeleteShader(fragmentShaderManual);
    GLint objectColorLoc = glGetUniformLocation(shaderProgramManual, "objectColor");

    // Готовим буферы для наших 2D-координат
    unsigned int VBO_MANUAL, VAO_MANUAL, EBO_MANUAL;
    glGenVertexArrays(1, &VAO_MANUAL);
    glGenBuffers(1, &VBO_MANUAL);
    glGenBuffers(1, &EBO_MANUAL);

    glBindVertexArray(VAO_MANUAL);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_MANUAL);
    // Резервируем место в буфере. GL_DYNAMIC_DRAW, потому что мы будем
    // перезаписывать эти данные в каждом кадре.
    glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec2) * 18, nullptr, GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO_MANUAL);
    // Индексы загружаем один раз, они не меняются.
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), (void*)0);
    glEnableVertexAttribArray(0);

    // Отвязываем буферы, чтобы случайно их не изменить
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glLineWidth(2.0f); // Делаем линии чуть толще
    int numVertices = sizeof(vertices) / (3 * sizeof(float));

    // Главный цикл рендеринга
    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Задаем камеру и проекцию. Они постоянны для всех объектов в кадре.
        glm::mat4 view = createViewMatrix(glm::vec3(3.0f, 2.0f, 4.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 projection = createProjectionMatrix(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);

        // Рисуем основной объект
        {
            glm::mat4 translationMatrix = createTranslationMatrix(objectPos);
            glm::mat4 scaleMatrix = createScaleMatrix(objectScale);
            glm::mat4 rotationMatrix = createRotationMatrixY(glm::radians(objectAngles.y)) * createRotationMatrixX(glm::radians(objectAngles.x)) * createRotationMatrixZ(glm::radians(objectAngles.z));
            glm::mat4 modelOriginal = translationMatrix * rotationMatrix * scaleMatrix;

            // Считаем 2D проекции для всех вершин
            calculateManualProjection(vertices, numVertices, modelOriginal, view, projection);

            glUseProgram(shaderProgramManual);
            glUniform3f(objectColorLoc, 1.0f, 1.0f, 0.0f); // Желтый цвет
            glBindVertexArray(VAO_MANUAL);

            // Обновляем данные в VBO новыми 2D-координатами
            glBindBuffer(GL_ARRAY_BUFFER, VBO_MANUAL);
            glBufferSubData(GL_ARRAY_BUFFER, 0, projectedVertices2D.size() * sizeof(glm::vec2), projectedVertices2D.data());

            glDrawElements(GL_LINES, sizeof(indices) / sizeof(unsigned int), GL_UNSIGNED_INT, 0);
        }

        // Рисуем отраженную копию, если выбрана плоскость
        if (reflectionPlane > 0)
        {
            glm::mat4 translationMatrix = createTranslationMatrix(objectPos);
            glm::mat4 scaleMatrix = createScaleMatrix(objectScale);
            glm::mat4 rotationMatrix = createRotationMatrixY(glm::radians(objectAngles.y)) * createRotationMatrixX(glm::radians(objectAngles.x)) * createRotationMatrixZ(glm::radians(objectAngles.z));
            glm::mat4 modelOriginal = translationMatrix * rotationMatrix * scaleMatrix;

            // Матрица отражения - это просто масштабирование по одной из осей с коэффициентом -1
            glm::mat4 reflectionMatrix = glm::mat4(1.0f);
            switch (reflectionPlane) {
            case 1: reflectionMatrix = createScaleMatrix(glm::vec3(1.0f, 1.0f, -1.0f)); break; // Отражение отн. XY
            case 2: reflectionMatrix = createScaleMatrix(glm::vec3(1.0f, -1.0f, 1.0f)); break; // Отражение отн. XZ
            case 3: reflectionMatrix = createScaleMatrix(glm::vec3(-1.0f, 1.0f, 1.0f)); break; // Отражение отн. YZ
            }
            // Важно: сначала отражаем, потом применяем остальные трансформации
            glm::mat4 modelMirrored = reflectionMatrix * modelOriginal;

            calculateManualProjection(vertices, numVertices, modelMirrored, view, projection);

            glUniform3f(objectColorLoc, 0.0f, 1.0f, 1.0f); // Бирюзовый цвет для отражения

            // Снова обновляем VBO, теперь уже координатами отраженного объекта
            glBindBuffer(GL_ARRAY_BUFFER, VBO_MANUAL);
            glBufferSubData(GL_ARRAY_BUFFER, 0, projectedVertices2D.size() * sizeof(glm::vec2), projectedVertices2D.data());

            glDrawElements(GL_LINES, sizeof(indices) / sizeof(unsigned int), GL_UNSIGNED_INT, 0);
        }

        // Рисуем оси координат
        {
            // Для осей матрица модели единичная, они неподвижны в центре мира
            glm::mat4 modelAxes = glm::mat4(1.0f);
            int numAxisVertices = 6;

            calculateManualProjection(axisVertices, numAxisVertices, modelAxes, view, projection);

            glBindBuffer(GL_ARRAY_BUFFER, VBO_MANUAL);
            glBufferSubData(GL_ARRAY_BUFFER, 0, projectedVertices2D.size() * sizeof(glm::vec2), projectedVertices2D.data());

            // Оси рисуем по очереди, меняя цвет для каждой
            glUniform3f(objectColorLoc, 1.0f, 0.0f, 0.0f); // X - красная
            glDrawArrays(GL_LINES, 0, 2);

            glUniform3f(objectColorLoc, 0.0f, 1.0f, 0.0f); // Y - зеленая
            glDrawArrays(GL_LINES, 2, 2);

            glUniform3f(objectColorLoc, 0.0f, 0.0f, 1.0f); // Z - синяя
            glDrawArrays(GL_LINES, 4, 2);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Очищаем ресурсы
    glDeleteVertexArrays(1, &VAO_MANUAL);
    glDeleteBuffers(1, &VBO_MANUAL);
    glDeleteBuffers(1, &EBO_MANUAL);
    glDeleteProgram(shaderProgramManual);
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
    // Движение
    float moveSpeed = 0.05f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) objectPos.y += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) objectPos.y -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) objectPos.x -= moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) objectPos.x += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) objectPos.z += moveSpeed;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) objectPos.z -= moveSpeed;
    // Вращение
    float rotationSpeed = 1.5f;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) objectAngles.x += rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) objectAngles.x -= rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) objectAngles.y += rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) objectAngles.y -= rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_COMMA) == GLFW_PRESS) objectAngles.z += rotationSpeed;
    if (glfwGetKey(window, GLFW_KEY_PERIOD) == GLFW_PRESS) objectAngles.z -= rotationSpeed;
    // Масштаб
    float scaleSpeed = 0.01f;
    if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS) objectScale += scaleSpeed;
    if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS) { glm::vec3 minScale(0.01f); objectScale = glm::max(objectScale - scaleSpeed, minScale); }
    // Сброс
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        objectPos = glm::vec3(0.0f, 0.0f, 0.0f);
        objectAngles = glm::vec3(0.0f, 0.0f, 0.0f);
        objectScale = glm::vec3(1.0f, 1.0f, 1.0f);
    }
    // Выбор плоскости отражения
    if (glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS) { reflectionPlane = 1; std::cout << "Reflection Plane: XY" << std::endl; }
    if (glfwGetKey(window, GLFW_KEY_F2) == GLFW_PRESS) { reflectionPlane = 2; std::cout << "Reflection Plane: XZ" << std::endl; }
    if (glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS) { reflectionPlane = 3; std::cout << "Reflection Plane: YZ" << std::endl; }
    if (glfwGetKey(window, GLFW_KEY_F4) == GLFW_PRESS) { reflectionPlane = 0; std::cout << "Reflection Disabled" << std::endl; }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}