#include "glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

#define GLHW_DDL
#define GLEW_DDL

#include "GL/glew.h"
#include "GLFW/glfw3.h"
#include <iostream>
#include "Model.h"

glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 5.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

float yaw = -90.0f;
float pitch = 0.0f;
float lastX = 512.0f;
float lastY = 512.0f;
bool firstMouse = true;
float mouseSensitivity = 0.1f;
float cameraSpeed = 0.005f;

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    xoffset *= mouseSensitivity;
    yoffset *= mouseSensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
        pitch = 89.0f;

    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 front;

    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    cameraFront = glm::normalize(front);
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos += cameraSpeed * cameraFront;

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos -= cameraSpeed * cameraFront;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

int main()
{
    std::cout << "3D Model Viewer with Assimp\n";
    std::cout << "Controls: WASD - move, Mouse - look around, ESC - exit\n";

    if (!glfwInit())
    {
        fprintf(stderr, "ERROR GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* MyWindow =
        glfwCreateWindow(1024, 768, "My window - Camera Lab4", NULL, NULL);

    if (!MyWindow)
    {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(MyWindow);

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
    {
        fprintf(stderr, "ERROR GLEW\n");
        return 1;
    }

    glfwSetCursorPosCallback(MyWindow, mouse_callback);
    glfwSetInputMode(MyWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    const char* vert_shader =
        "#version 460\n"
        "layout(location=0) in vec3 aPos;"
        "layout(location=1) in vec3 aNormal;"

        "out vec3 FragPos;"
        "out vec3 Normal;"

        "uniform mat4 model;"
        "uniform mat4 view;"
        "uniform mat4 projection;"
        "uniform mat3 normalMatrix;"

        "void main(){"
        "FragPos = vec3(model * vec4(aPos,1.0));"
        "Normal = normalMatrix * aNormal;"
        "gl_Position = projection * view * model * vec4(aPos,1.0);"
        "}";

    const char* frag_shader =
        "#version 460\n"

        "struct Material{"
        "vec3 ambient;"
        "vec3 diffuse;"
        "vec3 specular;"
        "float shininess;"
        "};"

        "struct Light{"
        "vec3 position;"
        "vec3 ambient;"
        "vec3 diffuse;"
        "vec3 specular;"
        "};"

        "in vec3 FragPos;"
        "in vec3 Normal;"

        "uniform Material material;"
        "uniform Light light;"
        "uniform vec3 viewPos;"

        "out vec4 frag_colour;"

        "void main(){"

        "vec3 ambient = light.ambient * material.ambient;"

        "vec3 norm = normalize(Normal);"
        "vec3 lightDir = normalize(light.position - FragPos);"
        "float diff = max(dot(norm, lightDir), 0.0);"
        "vec3 diffuse = light.diffuse * (diff * material.diffuse);"

        "vec3 viewDir = normalize(viewPos - FragPos);"
        "vec3 reflectDir = reflect(-lightDir, norm);"
        "float spec = pow(max(dot(viewDir, reflectDir),0.0), material.shininess);"
        "vec3 specular = light.specular * (spec * material.specular);"

        "vec3 result = ambient + diffuse + specular;"
        "frag_colour = vec4(result,1.0);"
        "}";

    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vert_shader, NULL);
    glCompileShader(vs);

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &frag_shader, NULL);
    glCompileShader(fs);

    GLuint shader_program = glCreateProgram();
    glAttachShader(shader_program, vs);
    glAttachShader(shader_program, fs);
    glLinkProgram(shader_program);

    glDeleteShader(vs);
    glDeleteShader(fs);

    glEnable(GL_DEPTH_TEST);

    Model ourModel("model.obj");

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::scale(model, glm::vec3(0.5f));

    int screenWidth, screenHeight;
    glfwGetFramebufferSize(MyWindow, &screenWidth, &screenHeight);

    glm::mat4 projection =
        glm::perspective(glm::radians(45.0f),
            (float)screenWidth / screenHeight,
            0.1f,
            100.0f);

    while (!glfwWindowShouldClose(MyWindow))
    {
        processInput(MyWindow);
        glfwPollEvents();

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view =
            glm::lookAt(cameraPos,
                cameraPos + cameraFront,
                cameraUp);

        glm::mat3 normalMatrix =
            glm::transpose(glm::inverse(glm::mat3(model)));

        glUseProgram(shader_program);

        glUniformMatrix4fv(
            glGetUniformLocation(shader_program, "model"),
            1,
            GL_FALSE,
            glm::value_ptr(model));

        glUniformMatrix4fv(
            glGetUniformLocation(shader_program, "view"),
            1,
            GL_FALSE,
            glm::value_ptr(view));

        glUniformMatrix4fv(
            glGetUniformLocation(shader_program, "projection"),
            1,
            GL_FALSE,
            glm::value_ptr(projection));

        glUniformMatrix3fv(
            glGetUniformLocation(shader_program, "normalMatrix"),
            1,
            GL_FALSE,
            glm::value_ptr(normalMatrix));

        glUniform3f(
            glGetUniformLocation(shader_program, "light.position"),
            1.2f, 1.0f, 2.0f);

        glUniform3f(
            glGetUniformLocation(shader_program, "light.ambient"),
            0.1f, 0.1f, 0.1f);

        glUniform3f(
            glGetUniformLocation(shader_program, "light.diffuse"),
            0.8f, 0.8f, 0.8f);

        glUniform3f(
            glGetUniformLocation(shader_program, "light.specular"),
            1.0f, 1.0f, 1.0f);

        glUniform3f(
            glGetUniformLocation(shader_program, "material.ambient"),
            1.0f, 0.5f, 0.31f);

        glUniform3f(
            glGetUniformLocation(shader_program, "material.diffuse"),
            1.0f, 0.5f, 0.31f);

        glUniform3f(
            glGetUniformLocation(shader_program, "material.specular"),
            0.5f, 0.5f, 0.5f);

        glUniform1f(
            glGetUniformLocation(shader_program, "material.shininess"),
            32.0f);

        glUniform3fv(
            glGetUniformLocation(shader_program, "viewPos"),
            1,
            glm::value_ptr(cameraPos));

        ourModel.Draw(shader_program);

        glfwSwapBuffers(MyWindow);
    }

    glDeleteProgram(shader_program);
    glfwTerminate();

    return 0;
}