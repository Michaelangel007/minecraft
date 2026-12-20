#pragma once
#ifndef SHADER_H
#define SHADER_H

#include <string>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

enum ShaderTypes_e {
      SHADER_SKYBOX
    , SHADER_LIGHT
    , SHADER_TERRAIN_SANS_SHADOW
    , SHADER_TERRAIN_WITH_SHADOW
    , NUM_SHADERS
};

struct ShaderSource_t {
    const char *pVertexFileName;
    const char *pFragmentFileName;
};

class Shader_t {

public:
	bool   ShaderLoad( const ShaderSource_t *pShaderSources );

public:
	GLuint                     hProgram;
};

//  Globals
	extern Shader_t       gaShaders      [ NUM_SHADERS ];
	extern ShaderSource_t gaShaderSources[ NUM_SHADERS ];

#endif // SHADER_H