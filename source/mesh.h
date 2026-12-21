#pragma once
#ifndef MESH_H_INCLUDE
#define MESH_H_INCLUDE

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vector>

struct Mesh {
    GLuint             VAO;
    GLuint             VBO;
    GLuint             VBONorm;
    GLuint             hTextureId;
    std::vector<float> vertices;
    std::vector<float> normales;

    // Mirror shader uniforms
    glm::mat4          model;
    glm::vec4          color;
    float              nAmbientIntensity;
    int                shininess;
    bool               enableTexture;
};

typedef std::vector<Mesh*> MeshList_t;

enum MeshType_e
{
      MESH_TYPE_OPAQUE_WITH_SHADOWS
    , MESH_TYPE_OPAQUE_SANS_SHADOWS
    , MESH_TYPE_TRANSPARENT_WITH_SHADOWS
    , MESH_TYPE_TRANSPARENT_SANS_SHADOWS
    , MESH_TYPE_PLANT
    , NUM_MESH_TYPES
};
extern MeshList_t gMeshList[ NUM_MESH_TYPES ];

void cleanupMeshes();

void addTopFace   (std::vector<float>& vertices, int ix, int iy, int iz, float u, float v);
void addBottomFace(std::vector<float>& vertices, int ix, int iy, int iz, float u, float v);
void addXPosFace  (std::vector<float>& vertices, int ix, int iy, int iz, float u, float v);
void addXNegFace  (std::vector<float>& vertices, int ix, int iy, int iz, float u, float v);
void addZPosFace  (std::vector<float>& vertices, int ix, int iy, int iz, float u, float v);
void addZNegFace  (std::vector<float>& vertices, int ix, int iy, int iz, float u, float v);
void addPlantFace (std::vector<float>& vertices, int ix, int iy, int iz, float u, float v);

#endif // MESH_H_INCLUDE
