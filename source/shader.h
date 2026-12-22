#pragma once
#ifndef SHADER_H
#define SHADER_H

#include <array>
#include <initializer_list>
#include <string>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

// NOTE: This should match .glsl
const int MAX_LIGHTS  = 8;
const int MAX_SHADOWS = 8;

// NOTE: This should match MainFrag.glsl: struct Light and shader.h: LightUniformLocations_t
struct LightUniformLocations_t {
    GLint position         = -1;
    GLint direction        = -1;
    GLint lightType        = -1;
    GLint ambient          = -1; // Color
    GLint diffuse          = -1;
    GLint specular         = -1;
    GLint distance         = -1;
    GLint castshadow       = -1;
    GLint lightSpaceMatrix = -1;
    GLint PCFSize          = -1;
    GLint shadowIndex      = -1;
};

enum ShaderTypes_e {
      SHADER_SKYBOX
    , SHADER_LIGHT
    , SHADER_TERRAIN_SANS_SHADOW
    , SHADER_TERRAIN_WITH_SHADOW
    , NUM_SHADERS
};

extern GLuint ghShaderLastProgram;

enum UniformVariable_e {
      UNIFORM_VAR_MATRIX_MODEL
    , UNIFORM_VAR_MATRIX_VIEW
    , UNIFORM_VAR_MATRIX_PROJ
    , UNIFORM_VAR_MATRIX_LIGHT_SPACE
    , UNIFORM_VAR_VIEW_POS
    , UNIFORM_VAR_GAMMA
    , UNIFORM_VAR_NUM_LIGHTS
    , UNIFORM_VAR_ENABLE_TEXTURE
    , UNIFORM_VAR_ENABLE_WIND
    , UNIFORM_VAR_TIME
    , UNIFORM_VAR_WIND_STRENGTH
    , UNIFORM_VAR_WIND_DIRECTION
    , UNIFORM_VAR_MAT_COLOR
    , UNIFORM_VAR_MAT_SHININESS
    , UNIFORM_VAR_MAT_AMBIENT_INTENSITY
    , UNIFORM_VAR_MAT_ENABLE_TEXTURE
    , UNIFORM_VAR_MAT_TEXT
    , UNIFORM_VAR_COLOR
    , UNIFORM_VAR_TEXTURE        // sampler2D
    , UNIFORM_VAR_SKYBOX         // samplerCube
    , MAX_UNIFORM_VARS
};

// Provides mapping from name to run-time constant
enum UniformType_e {
      UNIFORM_NOT_USED = -1
    , UNIFORM_SCALAR_1F  // literal  float  glUniform1f       (int uniform, float value)
    , UNIFORM_SCALAR_1I  // literal  int	glUniform1i       (int uniform, int value) // bool or sampler2D
    , UNIFORM_SCALAR_3F  // literal  vec3   glUniform3f       (int uniform, float x, float y, float z)
    , UNIFORM_VECTOR_3FV // pointer  vec3   glUniform3fv      (int uniform, &array[0])
    , UNIFORM_VECTOR_4FV // pointer  vec4   glUniform4fv      (int uniform, &array[0])
    , UNIFORM_MATRIX_4FV // pointer  mat4   glUniformMatrix4fv(int uniform, &array[0])
    , NUM_UNIFORM_TYPES
};

// Note: We don't need
//   UniformVariable_e var;
// since this is an array where the var is the element index.
struct UniformDescription_t {
    GLint             handle;
    std::string       name;
    UniformType_e     type;
};

class Shader_t {

public:
    static void InitShaders();

    bool   ShaderLoad( const ShaderTypes_e iShader );

    void   ShaderBegin() {
        assert( shShaderLastProgram == 0 );
#if _DEBUG
        if (shShaderLastProgram > 0) {
            printf( "WARNING: ShaderBegin() ShaderEnd() unmatched!\n" );
        }
#endif
        if (hProgram > 0) {
            glUseProgram( hProgram );
            shShaderLastProgram = hProgram;
        }
    }

    void ShaderEnd() {
        shShaderLastProgram = 0;
    }

    inline void assertUniformVar(const UniformVariable_e& var, const UniformType_e& expectType ) {
        assert( var < MAX_UNIFORM_VARS );
        assert( saShaderUniformDesc[var].type == expectType );
        assert( aUniformHandles[ var ] >= 0 );
    }

    void setUniform1i(const UniformVariable_e var, int value) {
        assertUniformVar( var, UNIFORM_SCALAR_1I );
        GLuint key = aUniformHandles[ var ];
        glUniform1i( key, value );
    }

    void setUniform4fv(const UniformVariable_e var, float* values) {
        assertUniformVar( var, UNIFORM_VECTOR_4FV );
        GLuint key = aUniformHandles[ var ];
        glUniform4fv( key, 1, values );
    }

    void setUniformMatrix(const UniformVariable_e var, float* values) {
        assertUniformVar( var, UNIFORM_MATRIX_4FV );
        GLuint key = aUniformHandles[ var ];
        glUniformMatrix4fv(key, 1, GL_FALSE, values);
    }

private:
    void cacheArrayUniforms();
    void cacheUniform(const UniformVariable_e var);
    void cacheUniforms(std::initializer_list<UniformVariable_e> vars);
    void getUniforms(const ShaderTypes_e iShader);

    static GLuint                                             shShaderLastProgram;
    static std::array<UniformDescription_t, MAX_UNIFORM_VARS> saShaderUniformDesc;

public:
	GLuint                     hProgram;

    // Per-shader cached uniform and array uniforms
    std::array<GLint                  , MAX_UNIFORM_VARS> aUniformHandles;
    std::array<LightUniformLocations_t, MAX_LIGHTS      > aUniformLightHandles;
    std::array<GLint                  , MAX_SHADOWS     > aUniformShadowMapHandles;
};

//  Globals
    extern Shader_t       gaShaders      [ NUM_SHADERS ];

#endif // SHADER_H