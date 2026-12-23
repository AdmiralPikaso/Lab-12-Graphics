#if defined(_WIN32) && !defined(NOMINMAX)
#define NOMINMAX
#endif

#include <SFML/OpenGL.hpp>
#include <SFML/Window.hpp>

#include "GradientShapes.h"

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#ifdef _WIN32
#define GL_CALL APIENTRY
#else
#define GL_CALL
#endif

namespace
{
    constexpr GLenum vertexShaderType = 0x8B31;
    constexpr GLenum fragmentShaderType = 0x8B30;
    constexpr GLenum compileStatus = 0x8B81;
    constexpr GLenum linkStatus = 0x8B82;
    constexpr GLenum arrayBuffer = 0x8892;
    constexpr GLenum staticDraw = 0x88E4;
    constexpr GLenum texture0 = 0x84C0;
    constexpr GLenum texture1 = 0x84C1;

    constexpr char vertexSource[] = R"glsl(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aColor;
layout(location = 2) in vec2 aTexCoord;

uniform int shape;
uniform vec3 translation;
uniform vec2 scale;
out vec3 vertexColor;
out vec2 texCoord;

vec3 rotateXY(vec3 p, float angleX, float angleY)
{
    float cx = cos(radians(angleX));
    float sx = sin(radians(angleX));
    float cy = cos(radians(angleY));
    float sy = sin(radians(angleY));

    // Yaw around Y first, then pitch around X. This gives the cube a proper
    // isometric silhouette with a vertex at the top and bottom instead of
    // flat horizontal edges that looked like the cube was clipped.
    p = vec3(cy * p.x + sy * p.z, p.y, -sy * p.x + cy * p.z);
    return vec3(p.x, cx * p.y - sx * p.z, sx * p.y + cx * p.z);
}

void main()
{
    vertexColor = aColor;
    texCoord = aTexCoord;

    if (shape == 0)
    {
        // Rotate around X and Y so three faces are visible.
        vec3 p = rotateXY(aPosition, -2.0, 6.0) + translation;

        const float nearPlane = 0.1;
        const float farPlane = 20.0;
        float distance = 7.0 - p.z;
        float depth = ((farPlane + nearPlane) * distance - 2.0 * farPlane * nearPlane)
                      / (farPlane - nearPlane);
        gl_Position = vec4(7.8 * p.xy, depth, distance);
    }
    else if (shape == 1 || shape == 3)
    {
        vec3 p = rotateXY(aPosition, 35.264, 45.0);
        const float cubeScale = 0.9;
        gl_Position = vec4(cubeScale * p.xy, -p.z, 1.0);
    }
    else
    {
        gl_Position = vec4(aPosition.xy * scale, 0.0, 1.0);
    }
}
)glsl";

    constexpr char fragmentSource[] = R"glsl(#version 330 core
in vec3 vertexColor;
in vec2 texCoord;
uniform int shape;
uniform sampler2D cubeTexture;
uniform sampler2D secondTexture;
uniform float colorWeight;
uniform float textureMix;
out vec4 fragmentColor;

void main()
{
    fragmentColor = vec4(vertexColor, 1.0);
    if (shape == 1)
        fragmentColor = mix(texture(cubeTexture, texCoord), fragmentColor, colorWeight);
    else if (shape == 3)
    {
        vec3 first = texture(cubeTexture, texCoord).rgb;
        vec3 second = texture(secondTexture, texCoord).rgb;
        fragmentColor = vec4(mix(first, second, textureMix), 1.0);
    }
}
)glsl";

    template <typename Function>
    Function load(const char* name)
    {
        const auto address = sf::Context::getFunction(name);
        if (!address)
            throw std::runtime_error(name);
        return reinterpret_cast<Function>(address);
    }

#define LOAD_GL(name, result, parameters) \
    using name##Function = result (GL_CALL*) parameters; \
    name##Function name = load<name##Function>(#name)

    struct OpenGlFunctions
    {
        LOAD_GL(glCreateShader, GLuint, (GLenum));
        LOAD_GL(glShaderSource, void, (GLuint, GLsizei, const char* const*, const GLint*));
        LOAD_GL(glCompileShader, void, (GLuint));
        LOAD_GL(glGetShaderiv, void, (GLuint, GLenum, GLint*));
        LOAD_GL(glGetShaderInfoLog, void, (GLuint, GLsizei, GLsizei*, char*));
        LOAD_GL(glDeleteShader, void, (GLuint));
        LOAD_GL(glCreateProgram, GLuint, ());
        LOAD_GL(glAttachShader, void, (GLuint, GLuint));
        LOAD_GL(glLinkProgram, void, (GLuint));
        LOAD_GL(glGetProgramiv, void, (GLuint, GLenum, GLint*));
        LOAD_GL(glGetProgramInfoLog, void, (GLuint, GLsizei, GLsizei*, char*));
        LOAD_GL(glUseProgram, void, (GLuint));
        LOAD_GL(glDeleteProgram, void, (GLuint));
        LOAD_GL(glGetUniformLocation, GLint, (GLuint, const char*));
        LOAD_GL(glUniform1i, void, (GLint, GLint));
        LOAD_GL(glUniform1f, void, (GLint, GLfloat));
        LOAD_GL(glUniform2f, void, (GLint, GLfloat, GLfloat));
        LOAD_GL(glUniform3f, void, (GLint, GLfloat, GLfloat, GLfloat));
        LOAD_GL(glActiveTexture, void, (GLenum));
        LOAD_GL(glGenVertexArrays, void, (GLsizei, GLuint*));
        LOAD_GL(glBindVertexArray, void, (GLuint));
        LOAD_GL(glDeleteVertexArrays, void, (GLsizei, const GLuint*));
        LOAD_GL(glGenBuffers, void, (GLsizei, GLuint*));
        LOAD_GL(glBindBuffer, void, (GLenum, GLuint));
        LOAD_GL(glBufferData, void, (GLenum, std::ptrdiff_t, const void*, GLenum));
        LOAD_GL(glDeleteBuffers, void, (GLsizei, const GLuint*));
        LOAD_GL(glEnableVertexAttribArray, void, (GLuint));
        LOAD_GL(glVertexAttribPointer, void, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*));
    };

#undef LOAD_GL
#undef GL_CALL

    const char* findSecondTexturePath()
    {
        static constexpr const char* candidates[] = {
            "assets/cube_texture.png",
            "Lab12/assets/cube_texture.png",
            "../../assets/cube_texture.png"
        };
        for (const char* path : candidates)
        {
            if (std::filesystem::exists(path))
                return path;
        }
        throw std::runtime_error(
            "Could not find texture image assets/cube_texture.png. "
            "Replace this file with any PNG/JPG/BMP image to change the texture.");
    }

    GLuint compileShader(const OpenGlFunctions& gl, GLenum type, const char* source)
    {
        const GLuint shader = gl.glCreateShader(type);
        gl.glShaderSource(shader, 1, &source, nullptr);
        gl.glCompileShader(shader);

        GLint compiled = GL_FALSE;
        gl.glGetShaderiv(shader, compileStatus, &compiled);
        if (!compiled)
        {
            char log[2048]{};
            gl.glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            gl.glDeleteShader(shader);
            throw std::runtime_error(log);
        }
        return shader;
    }

    struct Scene
    {
        const OpenGlFunctions& gl;
        GLuint vertexShader = 0;
        GLuint fragmentShader = 0;
        GLuint program = 0;
        GLuint vao = 0;
        GLuint vbo = 0;
        GLuint cubeTexture = 0;
        GLuint secondCubeTexture = 0;
        GLsizei tetrahedronCount = 0;
        GLsizei cubeCount = 0;
        GLsizei circleCount = 0;
        GLint shapeUniform = -1;
        GLint translationUniform = -1;
        GLint scaleUniform = -1;
        GLint colorWeightUniform = -1;
        GLint textureMixUniform = -1;

        ~Scene()
        {
            glDeleteTextures(1, &secondCubeTexture);
            glDeleteTextures(1, &cubeTexture);
            gl.glDeleteBuffers(1, &vbo);
            gl.glDeleteVertexArrays(1, &vao);
            gl.glUseProgram(0);
            gl.glDeleteProgram(program);
            gl.glDeleteShader(vertexShader);
            gl.glDeleteShader(fragmentShader);
        }

        void initialize()
        {
            vertexShader = compileShader(gl, vertexShaderType, vertexSource);
            fragmentShader = compileShader(gl, fragmentShaderType, fragmentSource);
            program = gl.glCreateProgram();
            gl.glAttachShader(program, vertexShader);
            gl.glAttachShader(program, fragmentShader);
            gl.glLinkProgram(program);

            GLint linked = GL_FALSE;
            gl.glGetProgramiv(program, linkStatus, &linked);
            if (!linked)
            {
                char log[2048]{};
                gl.glGetProgramInfoLog(program, sizeof(log), nullptr, log);
                throw std::runtime_error(log);
            }

            shapeUniform = gl.glGetUniformLocation(program, "shape");
            translationUniform = gl.glGetUniformLocation(program, "translation");
            scaleUniform = gl.glGetUniformLocation(program, "scale");
            colorWeightUniform = gl.glGetUniformLocation(program, "colorWeight");
            textureMixUniform = gl.glGetUniformLocation(program, "textureMix");
            gl.glUseProgram(program);
            gl.glUniform1i(gl.glGetUniformLocation(program, "cubeTexture"), 0);
            gl.glUniform1i(gl.glGetUniformLocation(program, "secondTexture"), 1);
            cubeTexture = createCubeTexture();
            secondCubeTexture = createSecondCubeTexture(findSecondTexturePath());
            gl.glActiveTexture(texture1);
            glBindTexture(GL_TEXTURE_2D, secondCubeTexture);
            gl.glActiveTexture(texture0);
            glBindTexture(GL_TEXTURE_2D, cubeTexture);

            auto vertices = makeTetrahedron();
            const auto cube = makeCube();
            const auto circle = makeCircle();
            tetrahedronCount = static_cast<GLsizei>(vertices.size());
            cubeCount = static_cast<GLsizei>(cube.size());
            circleCount = static_cast<GLsizei>(circle.size());
            vertices.insert(vertices.end(), cube.begin(), cube.end());
            vertices.insert(vertices.end(), circle.begin(), circle.end());

            gl.glGenVertexArrays(1, &vao);
            gl.glBindVertexArray(vao);
            gl.glGenBuffers(1, &vbo);
            gl.glBindBuffer(arrayBuffer, vbo);
            gl.glBufferData(arrayBuffer, vertices.size() * sizeof(Vertex), vertices.data(), staticDraw);

            gl.glEnableVertexAttribArray(0);
            gl.glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
            gl.glEnableVertexAttribArray(1);
            gl.glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                reinterpret_cast<const void*>(offsetof(Vertex, color)));
            gl.glEnableVertexAttribArray(2);
            gl.glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                reinterpret_cast<const void*>(offsetof(Vertex, texCoord)));
        }
    };

    struct Controls
    {
        sf::Vector3f translation{ 0.12f, -0.18f, 0.0f };
        sf::Vector2f scale{ 1.0f, 0.625f };
        float colorWeight = 0.5f;
        float textureMix = 0.5f;

        void onKey(sf::Keyboard::Key key)
        {
            constexpr float step = 0.05f;
            using Key = sf::Keyboard::Key;
            switch (key)
            {
            case Key::A: translation.x -= step; break;
            case Key::D: translation.x += step; break;
            case Key::S: translation.y -= step; break;
            case Key::W: translation.y += step; break;
            case Key::Q: translation.z -= step; break;
            case Key::E: translation.z += step; break;
            case Key::Z: colorWeight -= step; break;
            case Key::X: colorWeight += step; break;
            case Key::C: textureMix -= step; break;
            case Key::V: textureMix += step; break;
            case Key::Left:  scale.x -= step; break;
            case Key::Right: scale.x += step; break;
            case Key::Down:  scale.y -= step; break;
            case Key::Up:    scale.y += step; break;
            default: break;
            }

            translation.z = std::clamp(translation.z, -2.0f, 1.5f);
            colorWeight = std::clamp(colorWeight, 0.0f, 1.0f);
            textureMix = std::clamp(textureMix, 0.0f, 1.0f);
            scale.x = std::clamp(scale.x, 0.1f, 1.25f);
            scale.y = std::clamp(scale.y, 0.1f, 1.25f);
        }
    };

    void draw(const Scene& scene, const Controls& controls, sf::Vector2u size)
    {
        const auto width = static_cast<GLsizei>(size.x);
        const auto height = static_cast<GLsizei>(size.y);
        const GLsizei side = std::min(width / 4, height);
        const GLint x = (width - 4 * side) / 2;
        const GLint y = (height - side) / 2;

        const auto& gl = scene.gl;
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        gl.glUseProgram(scene.program);
        gl.glBindVertexArray(scene.vao);

        glViewport(x, y, side, side);
        gl.glUniform1i(scene.shapeUniform, 0);
        gl.glUniform3f(scene.translationUniform, controls.translation.x,
            controls.translation.y, controls.translation.z);
        glDrawArrays(GL_TRIANGLES, 0, scene.tetrahedronCount);

        glViewport(x + side, y, side, side);
        gl.glUniform1i(scene.shapeUniform, 1);
        gl.glUniform1f(scene.colorWeightUniform, controls.colorWeight);
        gl.glActiveTexture(texture0);
        glBindTexture(GL_TEXTURE_2D, scene.cubeTexture);
        gl.glActiveTexture(texture1);
        glBindTexture(GL_TEXTURE_2D, scene.secondCubeTexture);
        glDrawArrays(GL_TRIANGLES, scene.tetrahedronCount, scene.cubeCount);

        glViewport(x + 2 * side, y, side, side);
        gl.glUniform1i(scene.shapeUniform, 2);
        gl.glUniform2f(scene.scaleUniform, controls.scale.x, controls.scale.y);
        glDrawArrays(GL_TRIANGLE_FAN, scene.tetrahedronCount + scene.cubeCount, scene.circleCount);

        glViewport(x + 3 * side, y, side, side);
        gl.glUniform1i(scene.shapeUniform, 3);
        gl.glUniform1f(scene.textureMixUniform, controls.textureMix);
        glDrawArrays(GL_TRIANGLES, scene.tetrahedronCount, scene.cubeCount);
    }
}

int main()
{
    try
    {
        sf::ContextSettings settings;
        settings.depthBits = 24;
        settings.majorVersion = 3;
        settings.minorVersion = 3;
        settings.attributeFlags = sf::ContextSettings::Core;

        sf::Window window(sf::VideoMode({ 1500, 500 }), "Lab 12 - Gradient Shapes",
            sf::Style::Default, sf::State::Windowed, settings);
        if (!window.isOpen() || !window.setActive())
            throw std::runtime_error("Could not activate the OpenGL window");

        window.setFramerateLimit(60);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glEnable(GL_DEPTH_TEST);

        const OpenGlFunctions gl;
        Scene scene{ gl };
        scene.initialize();
        Controls controls;

        while (true)
        {
            while (const auto event = window.pollEvent())
            {
                if (event->is<sf::Event::Closed>())
                    return 0;

                if (const auto* key = event->getIf<sf::Event::KeyPressed>())
                {
                    if (key->code == sf::Keyboard::Key::Escape)
                        return 0;
                    controls.onKey(key->code);
                }
            }

            draw(scene, controls, window.getSize());
            window.display();
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
