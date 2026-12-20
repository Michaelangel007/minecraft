#include <stdio.h>

#include <fstream>
#include <sstream>
#include <string>

#include "shader.h"
#include "render.hpp"

// Private
	GLuint ghShaderLastProgram = 0;

// Globals
    Shader_t       gaShaders      [ NUM_SHADERS ];
    ShaderSource_t gaShaderSources[ NUM_SHADERS ] = {
          { "SkyboxVertex.glsl"     , "SkyboxFrag.glsl"      } // SHADER_SKYBOX
        , { "LightVertex.glsl"      , "LightFrag.glsl"       } // SHADER_LIGHT
        , { "MainVertex.glsl"       , "MainFrag.glsl"        } // SHADER_TERRAIN_SANS_SHADOW
        , { "DepthShadowVertex.glsl", "DepthShadowFrag.glsl" } // SHADER_TERRAIN_WITH_SHADOW
    };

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

GLuint shaderLoader(const char* vertexShaderFileName, const char* fragmentShaderFileName) {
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


bool Shader_t::ShaderLoad( const ShaderSource_t *pShaderSources ) {
	assert( pShaderSources );
    hProgram = shaderLoader( pShaderSources->pVertexFileName, pShaderSources->pFragmentFileName );

    if (!hProgram) {
        printf( "ERROR: Renderer: Unable to load shader.\n" );
        return false;
    }

    return true;
}
