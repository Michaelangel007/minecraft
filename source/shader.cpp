#include <stdio.h>

#include <array>
#include <fstream>
#include <sstream>
#include <string>

#include "shader.h"
#include "render.hpp"

// Private
    GLuint Shader_t::shShaderLastProgram = 0;

    std::array<UniformDescription_t, MAX_UNIFORM_VARS> Shader_t::saShaderUniformDesc = {{
          { -1, "model"                , UNIFORM_MATRIX_4FV } // UNIFORM_VAR_MATRIX_MODEL          glUniformMatrix4fv
        , { -1, "view"                 , UNIFORM_MATRIX_4FV } // UNIFORM_VAR_MATRIX_VIEW           glUniformMatrix4fv
        , { -1, "projection"           , UNIFORM_MATRIX_4FV } // UNIFORM_VAR_MATRIX_PROJ           glUniformMatrix4fv
        , { -1, "lightSpaceMatrix"     , UNIFORM_MATRIX_4FV } // UNIFORM_VAR_MATRIX_LIGHT_SPACE    glUniformMatrix4fv
        , { -1, "viewPos"              , UNIFORM_VECTOR_3FV } // UNIFORM_VAR_VIEW_POS              glUniform3fv
        , { -1, "gamma"                , UNIFORM_SCALAR_1F  } // UNIFORM_VAR_GAMMA                 glUniform1f
        , { -1, "numLights"            , UNIFORM_SCALAR_1I  } // UNIFORM_VAR_NUM_LIGHTS            glUniform1i
        , { -1, "enableTexture"        , UNIFORM_SCALAR_1I  } // UNIFORM_VAR_ENABLE_TEXTURE        glUniform1i
        , { -1, "enableWind"           , UNIFORM_SCALAR_1I  } // UNIFORM_VAR_ENABLE_WIND           glUniform1i
        , { -1, "time"                 , UNIFORM_SCALAR_1F  } // UNIFORM_VAR_TIME                  glUniform1f
        , { -1, "windStrength"         , UNIFORM_SCALAR_1F  } // UNIFORM_VAR_WIND_STRENGTH         glUniform1f
        , { -1, "windDirection"        , UNIFORM_SCALAR_3F  } // UNIFORM_VAR_WIND_DIRECTION        glUniform3f
        , { -1, "mat.color"            , UNIFORM_VECTOR_4FV } // UNIFORM_VAR_MAT_COLOR             glUniform4fv
        , { -1, "mat.shininess"        , UNIFORM_SCALAR_1I  } // UNIFORM_VAR_MAT_SHININESS         glUniform1i
        , { -1, "mat.nAmbientIntensity", UNIFORM_SCALAR_1F  } // UNIFORM_VAR_MAT_AMBIENT_INTENSITY glUniform1f
        , { -1, "mat.enableTexture"    , UNIFORM_SCALAR_1I  } // UNIFORM_VAR_MAT_ENABLE_TEXTURE    glUniform1i
        , { -1, "mat.text"             , UNIFORM_SCALAR_1I  } // UNIFORM_VAR_MAT_TEXT              glUniform1i (sampler2D unit)
        , { -1, "color"                , UNIFORM_VECTOR_4FV } // UNIFORM_VAR_COLOR                 glUniform4fv
        , { -1, "text"                 , UNIFORM_SCALAR_1I  } // UNIFORM_VAR_TEXTURE               glUniform1i (sampler2D unit)
        , { -1, "skybox"               , UNIFORM_SCALAR_1I  } // UNIFORM_VAR_SKYBOX                glUniform1i (samplerCube unit)
    }};

    struct ShaderSource_t {
        const char *pVertexFileName;
        const char *pFragmentFileName;
    };

    const static ShaderSource_t gaShaderSources[ NUM_SHADERS ] = {
          { "SkyboxVertex.glsl"     , "SkyboxFrag.glsl"      } // SHADER_SKYBOX
        , { "LightVertex.glsl"      , "LightFrag.glsl"       } // SHADER_LIGHT
        , { "MainVertex.glsl"       , "MainFrag.glsl"        } // SHADER_TERRAIN_SANS_SHADOW
        , { "DepthShadowVertex.glsl", "DepthShadowFrag.glsl" } // SHADER_TERRAIN_WITH_SHADOW
    };

// Globals
    Shader_t       gaShaders      [ NUM_SHADERS ];

// --- Util ---

char* loadShaderSource(const char* fileName) {
#ifdef _WIN32
    std::string root( "data\\shaders\\" );
#else
    std::string root( "data/shaders/" );
#endif
    std::string path = root + fileName;

    std::ifstream shaderFile(path.c_str());
    if (!shaderFile.is_open()) {
        printf( "ERROR: Unable to open shader file: %s\n", path.c_str() );
        return nullptr;
    }

    std::stringstream buffer;
    buffer << shaderFile.rdbuf();
    std::string shaderCode = buffer.str();

    const size_t SIZE = shaderCode.size();

    char* shaderSource = new char[SIZE + 1];
    std::copy(shaderCode.begin(), shaderCode.end(), shaderSource);
    shaderSource[SIZE] = '\0'; // Terminaison avec '\0'

    return shaderSource;
}

// TOOD: FIXME: memory leak in loadShaderSource()
GLuint compileShader( GLint shaderType, const char *shaderFilePath) {
    const int LOG_SIZE = 2048;
    char infoLog[ LOG_SIZE ];
    int  success;

    char* pShaderSource = loadShaderSource(shaderFilePath);
    assert( pShaderSource );
    if (!pShaderSource) {
        printf( "ERROR: Unable to load shader source from '%s'\n", shaderFilePath);
        return 0;
    }
#if _DEBUG
    else {
        printf( "--- 8< '%s' ---\n", shaderFilePath );
        printf( "%s\n", pShaderSource );
        printf( "--- '%s' >8 ---\n", shaderFilePath );
    }
#endif

    GLuint hShader = glCreateShader(shaderType);
    GL_ERROR();

    glShaderSource(hShader, 1, &pShaderSource, NULL);
    GL_ERROR();

    glCompileShader(hShader);
    GL_ERROR();

    glGetShaderiv(hShader, GL_COMPILE_STATUS, &success);
    GL_ERROR();

    if (!success) {
        const char *pShaderType = (shaderType == GL_VERTEX_SHADER)
            ? "VERTEX"
            : "FRAGMENT"
            ;

        glGetShaderInfoLog(hShader, LOG_SIZE, NULL, infoLog);
        printf( "ERROR: Renderer: Compiling %s shader '%s':\n%s\n", pShaderType, shaderFilePath, infoLog );
        return 0;
    }

    return hShader;
}

GLuint shaderLoader( const ShaderTypes_e iShader, const char* vertexShaderFileName, const char* fragmentShaderFileName) {
    const int LOG_SIZE = 2048;
    char infoLog[LOG_SIZE];
    int success;

    GLuint hVertexShader = compileShader( GL_VERTEX_SHADER, vertexShaderFileName);
    if (!hVertexShader) {
        return 0;
    }
    GL_ERROR();

    GLuint hFragmentShader = compileShader( GL_FRAGMENT_SHADER, fragmentShaderFileName);
    if (!hFragmentShader) {
        return 0;
    }
    GL_ERROR();

    GLuint hProgramShader = glCreateProgram();
    if (!hProgramShader) {
        return 0;
    }
    GL_ERROR();

    glAttachShader(hProgramShader, hVertexShader);
    GL_ERROR();

    glAttachShader(hProgramShader, hFragmentShader);
    GL_ERROR();

    glLinkProgram(hProgramShader);
    GL_ERROR();

    glGetProgramiv(hProgramShader, GL_LINK_STATUS, &success);
    GL_ERROR();

    if (!success) {
        glGetProgramInfoLog(hProgramShader, LOG_SIZE, NULL, infoLog);
        printf( "ERROR: Renderer: Unable to link shaders:\n * '%s'\n * '%s'\n%s\n", vertexShaderFileName, fragmentShaderFileName, infoLog );
        hProgramShader = 0;
    }

    glDeleteShader(hVertexShader);
    glDeleteShader(hFragmentShader);

    return hProgramShader;
}

void Shader_t::cacheArrayUniforms() {
    for (int i = 0; i < MAX_LIGHTS; ++i) {
        const std::string base = "u_lights[" + std::to_string(i) + "]";
        aUniformLightHandles[i].position         = glGetUniformLocation(hProgram, (base + ".vPosition"        ).c_str());
        aUniformLightHandles[i].direction        = glGetUniformLocation(hProgram, (base + ".vDirection"       ).c_str());
        aUniformLightHandles[i].lightType        = glGetUniformLocation(hProgram, (base + ".lightType"        ).c_str());
        aUniformLightHandles[i].ambient          = glGetUniformLocation(hProgram, (base + ".vAmbient"         ).c_str());
        aUniformLightHandles[i].diffuse          = glGetUniformLocation(hProgram, (base + ".vDiffuse"         ).c_str());
        aUniformLightHandles[i].specular         = glGetUniformLocation(hProgram, (base + ".vSpecular"        ).c_str());
        aUniformLightHandles[i].distance         = glGetUniformLocation(hProgram, (base + ".distance"         ).c_str());
        aUniformLightHandles[i].castshadow       = glGetUniformLocation(hProgram, (base + ".castshadow"       ).c_str());
        aUniformLightHandles[i].lightSpaceMatrix = glGetUniformLocation(hProgram, (base + ".mLightSpaceMatrix").c_str());
        aUniformLightHandles[i].PCFSize          = glGetUniformLocation(hProgram, (base + ".PCFSize"          ).c_str());
        aUniformLightHandles[i].shadowIndex      = glGetUniformLocation(hProgram, (base + ".shadowIndex"      ).c_str());
    }

    for (int i = 0; i < MAX_SHADOWS; ++i) {
        const std::string name = "u_tShadowMaps[" + std::to_string(i) + "]";
        aUniformShadowMapHandles[i] = glGetUniformLocation(hProgram, name.c_str());
    }
}

void Shader_t::cacheUniform(const UniformVariable_e var) {
    const UniformDescription_t& desc = saShaderUniformDesc[var];
    aUniformHandles[var] = glGetUniformLocation(hProgram, desc.name.c_str());
}

void Shader_t::cacheUniforms(std::initializer_list<UniformVariable_e> vars) {
    for (UniformVariable_e var : vars) {
        cacheUniform(var);
    }
}

void Shader_t::getUniforms(const ShaderTypes_e iShader) {
    assert( hProgram > 0 );
    glUseProgram( hProgram );

    // Default all uniforms to be unused so we can quickly tell
    // if a uniform was renamed
    aUniformHandles.fill(-1);

    switch (iShader) {
        case SHADER_SKYBOX:
            cacheUniforms({
                  UNIFORM_VAR_MATRIX_VIEW
                , UNIFORM_VAR_MATRIX_PROJ
                , UNIFORM_VAR_SKYBOX
            });
            break;

        case SHADER_LIGHT:
            cacheUniforms({
                  UNIFORM_VAR_MATRIX_MODEL
                , UNIFORM_VAR_MATRIX_VIEW
                , UNIFORM_VAR_MATRIX_PROJ
                , UNIFORM_VAR_COLOR
            });
            break;

        case SHADER_TERRAIN_SANS_SHADOW:
            cacheUniforms({
                  UNIFORM_VAR_MATRIX_MODEL
                , UNIFORM_VAR_MATRIX_VIEW
                , UNIFORM_VAR_MATRIX_PROJ
                , UNIFORM_VAR_MATRIX_LIGHT_SPACE
                , UNIFORM_VAR_VIEW_POS
                , UNIFORM_VAR_GAMMA
                , UNIFORM_VAR_NUM_LIGHTS
                , UNIFORM_VAR_ENABLE_WIND
                , UNIFORM_VAR_TIME
                , UNIFORM_VAR_WIND_STRENGTH
                , UNIFORM_VAR_WIND_DIRECTION
                , UNIFORM_VAR_MAT_COLOR
                , UNIFORM_VAR_MAT_SHININESS
                , UNIFORM_VAR_MAT_AMBIENT_INTENSITY
                , UNIFORM_VAR_MAT_ENABLE_TEXTURE
                , UNIFORM_VAR_MAT_TEXT
            });
            cacheArrayUniforms(); // lights[0..MAX_LIGHTS-1].* and shadowMaps[0..MAX_SHADOWS-1]
            break;

        case SHADER_TERRAIN_WITH_SHADOW:
            cacheUniforms({
                  UNIFORM_VAR_MATRIX_MODEL
                , UNIFORM_VAR_MATRIX_LIGHT_SPACE
                , UNIFORM_VAR_ENABLE_TEXTURE
                , UNIFORM_VAR_TEXTURE
            });
            break;
        default:
            printf( "ERROR: Shader: Invalid shader %d to get uniforms\n", iShader );
            break;
    }
}

void Shader_t::InitShaders() {
    for( int iShader = 0; iShader < NUM_SHADERS; iShader++ )
        gaShaders[ iShader ].ShaderLoad( (ShaderTypes_e) iShader );
}

bool Shader_t::ShaderLoad( const ShaderTypes_e iShader ) {
    assert( iShader < NUM_SHADERS );
    const ShaderSource_t *pShaderSources = &gaShaderSources[ iShader ];

	assert( pShaderSources );
    hProgram = shaderLoader( iShader, pShaderSources->pVertexFileName, pShaderSources->pFragmentFileName );

    if (!hProgram) {
        printf( "ERROR: Renderer: Unable to load shader.\n" );
        return false;
    }

    getUniforms( iShader );

    return true;
}
