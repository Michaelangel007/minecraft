#define STB_IMAGE_IMPLEMENTATION

#include <fstream>
#include <sstream>
#include <string>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <stb_image.h>
#include "mesh.h"
#include "render.hpp"

void GL_ERROR() {
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        printf( "ERROR: OpenGL: %08X\n", error );
        switch (error) {
            case GL_INVALID_OPERATION:
                printf( "INVALID OPERATION\n" );
                break;
            default:
                break;
        }
    }
}

GLuint hTextureAtlas = 0;

std::vector<std::string> SkyBoxFaces {
    "data/skybox/px.jpg", // right
    "data/skybox/nx.jpg", // left
    "data/skybox/py.jpg", // top
    "data/skybox/ny.jpg", // bottom
    "data/skybox/pz.jpg", // front
    "data/skybox/nz.jpg"  // back
};

const char* shaderPathSkyBoxVert = "data/shaders/SkyboxVertex.glsl";
const char* shaderPathSkyBoxFrag = "data/shaders/SkyboxFrag.glsl";
const char* shaderPathLightVert = "data/shaders/LightVertex.glsl";
const char* shaderPathLightFrag = "data/shaders/LightFrag.glsl";
const char* shaderPathMainVert = "data/shaders/MainVertex.glsl";
const char* shaderPathMainFrag = "data/shaders/MainFrag.glsl";
const char* shaderPathDepthVert = "data/shaders/DepthShadowVertex.glsl";
const char* shaderPathDepthFrag = "data/shaders/DepthShadowFrag.glsl";

GLFWwindow* window = nullptr;
extern Camera camera;


static unsigned int shaderSkybox;
static unsigned int shaderLight;
static unsigned int shaderProgram;
static unsigned int shaderProgramDepth;
static unsigned int VAO_SKY;
static unsigned int VAO_LIGHT;
static unsigned int cubemapTexture;

static std::vector<Light*> gLightList;

// Prototypes

    // Callbacks
    void framebuffer_size_callback(GLFWwindow* window, int width, int height);
    void mouse_callback(GLFWwindow* window, double xpos, double ypos);
    void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);

    unsigned int loadCubemap(std::vector<std::string> faces);

void SetupRender(const char * nom, Camera* cam) {
    if (InitGLFW(window, nom) == -1) std::cout << "Erreur in init GLFW" << std::endl;
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glEnable(GL_DEPTH_TEST);
    glfwSwapInterval(0);

    shaderSkybox = ShaderLoader(shaderPathSkyBoxVert, shaderPathSkyBoxFrag);
    shaderLight = ShaderLoader(shaderPathLightVert, shaderPathLightFrag);
    shaderProgram = ShaderLoader(shaderPathMainVert, shaderPathMainFrag);
    shaderProgramDepth = ShaderLoader(shaderPathDepthVert, shaderPathDepthFrag);

    cubemapTexture = loadCubemap(SkyBoxFaces);

    VAO_SKY = setupSkyboxVAO();
    VAO_LIGHT = setupLightVAO();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0, 1.0);
    camera = *cam;
}

void terminateRender() {
    cleanupMeshes();
    glfwTerminate();
}

// TODO: Should NOT be loading a texture file on EVERY mesh creation
void setMeshTextureFile(Mesh* mesh, const char* path) {
    if (!hTextureAtlas) {
        const int pixelArtMaxSize = 254;
        glGenTextures(1, &hTextureAtlas);
        glBindTexture(GL_TEXTURE_2D, hTextureAtlas);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        int width, height, nrChannels;
        unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 4); //force le 4 channels
        if (data) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

            bool isPixelArt = (width <= pixelArtMaxSize && height <= pixelArtMaxSize);
            if (isPixelArt) {
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            }else {
                glGenerateMipmap(GL_TEXTURE_2D);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            }
            std::cout << "Texture: " << path << " loaded with " << nrChannels << " channels" << std::endl;
        }
        else {
            std::cout << "Failed to load texture : " << path << std::endl;
        }
        stbi_image_free(data);
    }

    mesh->enableTexture = true;
    mesh->hTextureId = hTextureAtlas;
}

// TODO: Should NOT be allocating a new mesh, should be using object pooling
Mesh* setupMeshTexture(std::vector<float> vertices, const glm::vec3& position, bool IsTransparent, bool IsShadow, bool IsPlant) {
    Mesh* mesh = new Mesh();
    mesh->vertices = vertices;
    glGenVertexArrays(1, &mesh->VAO);
    glBindVertexArray(mesh->VAO);

    glGenBuffers(1, &mesh->VBO);//generate VBO
    glBindBuffer(GL_ARRAY_BUFFER, mesh->VBO);//VBO actif
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(0 * sizeof(float)));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(2);

    mesh->normales = computeNormalsTexture(vertices);

    glGenBuffers(1, &mesh->VBONorm);//generate VBO
    glBindBuffer(GL_ARRAY_BUFFER, mesh->VBONorm);//VBO actif
    glBufferData(GL_ARRAY_BUFFER, mesh->normales.size() * sizeof(float), mesh->normales.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)(0 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    mesh->model = glm::mat4(glm::translate(glm::mat4(1.0f), position));
    mesh->color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
    mesh->shininess = 32;
    mesh->ambianteLightMult = 0.8f;
    mesh->enableTexture = true;

         if ( IsPlant                   ) gMeshList[ MESH_TYPE_PLANT                    ].push_back(mesh);
    else if (!IsTransparent &&  IsShadow) gMeshList[ MESH_TYPE_OPAQUE_WITH_SHADOWS      ].push_back(mesh);
    else if ( IsTransparent &&  IsShadow) gMeshList[ MESH_TYPE_TRANSPARENT_WITH_SHADOWS ].push_back(mesh);
    else if (!IsTransparent && !IsShadow) gMeshList[ MESH_TYPE_OPAQUE_SANS_SHADOWS      ].push_back(mesh);
    else if ( IsTransparent && !IsShadow) gMeshList[ MESH_TYPE_TRANSPARENT_SANS_SHADOWS ].push_back(mesh);
    return mesh;
}

void updateMeshTexture(Mesh* mesh, std::vector<float> vertices) {
    mesh->vertices = vertices;

    glBindBuffer(GL_ARRAY_BUFFER, mesh->VBO);//VBO actif
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    mesh->normales = computeNormalsTexture(vertices);

    glBindBuffer(GL_ARRAY_BUFFER, mesh->VBONorm);
    glBufferData(GL_ARRAY_BUFFER, mesh->normales.size() * sizeof(float), mesh->normales.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);
}

void setMeshPosition(Mesh* mesh,const glm::vec3& position) {
    if (mesh == nullptr) return;
    mesh->model = glm::mat4(glm::translate(glm::mat4(1.0f), position));
}

void setMeshColor(Mesh* mesh, const glm::vec4& color) {
    if (mesh == nullptr) return;
        mesh->color = color;
}

void setMeshShininess(Mesh* mesh, int shininess) {
    if (mesh == nullptr) return;
    mesh->shininess = shininess;
}

void setMeshAmbianteLightMult(Mesh* mesh, float ambianteLightMult) {
    if (mesh == nullptr) return;
    mesh->ambianteLightMult = ambianteLightMult;
}

void renderScene() {
    camera.RenderStats.AddRenderFrameTime();
    camera.RenderStats.UpdateRenderStats( camera.RenderStats.nNumKeptFrames);
    double nFrameTimeMS = 1000.f * camera.RenderStats.nRenderFrame_DeltaSeconds;

    // NOTE: Do NOT output every frame
    // as excessive logging can cause a performance hit of ~60 FPS!
    if (camera.RenderStats.bReady) {
        camera.RenderStats.bReady = false;
        printf( "FPS: Avg = %8.3f, Min = %8.3f, %6.3f ms\n",
            camera.RenderStats.nAvgFPS,
            camera.RenderStats.nMinFPS,
            nFrameTimeMS
        );
    }

    RenderConfig_t *pConfig   = &camera.RenderConfig;
    const int SCREEN_WIDTH    = pConfig->nScreenWidth;
    const int SCREEN_HEIGHT   = pConfig->nScreenHeight;

    processInput(window);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(0);

    MeshType_e  meshType;
    MeshList_t *pMeshes;

    //calculating shadow
    glUseProgram(shaderProgramDepth);
    glCullFace(GL_FRONT);

    const int nLights = (int) gLightList.size();

    for (int i = 0; i < nLights; i++) {
        Light *pLight = gLightList[i];
        if (pLight->bCastsShadow && (pConfig->nFrameCounter % pConfig->nNumFramesShadowsAmortized == 0)) {
            glUniformMatrix4fv(glGetUniformLocation(shaderProgramDepth, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(getLightSpaceMatrix(pLight)));
            glViewport(0, 0, gLightList[i]->shadowWidth, gLightList[i]->shadowHeight);
            glBindFramebuffer(GL_FRAMEBUFFER, gLightList[i]->depthMapFBO);
            glClear(GL_DEPTH_BUFFER_BIT);
            glUniform1i(glGetUniformLocation(shaderProgramDepth, "enableTexture"), 0);

            meshType = MESH_TYPE_OPAQUE_WITH_SHADOWS;
            pMeshes = &gMeshList[ meshType ];
            for (size_t i = 0; i < pMeshes->size(); i++) {
                Mesh *pMesh = (*pMeshes)[i];

                glUniformMatrix4fv(glGetUniformLocation(shaderProgramDepth, "model"), 1, GL_FALSE, glm::value_ptr(glm::translate(pMesh->model, -camera.Position)));
                glBindVertexArray(pMesh->VAO);
                glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(pMesh->vertices.size() / 3));
            }

            meshType = MESH_TYPE_TRANSPARENT_WITH_SHADOWS;
            pMeshes = &gMeshList[ meshType ];
            for (size_t i = 0; i < pMeshes->size(); i++) {
                Mesh *pMesh = (*pMeshes)[i];

                glUniformMatrix4fv(glGetUniformLocation(shaderProgramDepth, "model"), 1, GL_FALSE, glm::value_ptr(glm::translate(pMesh->model, -camera.Position)));
                glBindVertexArray(pMesh->VAO);
                glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(pMesh->vertices.size() / 3));
            }

            meshType = MESH_TYPE_PLANT;
            pMeshes = &gMeshList[ meshType ];
            for (int i = 0; i < pMeshes->size(); i++) {
                Mesh *pMesh = (*pMeshes)[i];

                glActiveTexture(GL_TEXTURE0 + 0);
                glBindTexture(GL_TEXTURE_2D, pMesh->hTextureId);
                glUniform1i(glGetUniformLocation(shaderProgramDepth, "text"), 0);
                glUniform1i(glGetUniformLocation(shaderProgramDepth, "enableTexture"), 1);

                glUniformMatrix4fv(glGetUniformLocation(shaderProgramDepth, "model"), 1, GL_FALSE, glm::value_ptr(glm::translate(pMesh->model, -camera.Position)));
                glBindVertexArray(pMesh->VAO);
                glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(pMesh->vertices.size() / 3));
            }
        }
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glCullFace(GL_BACK);

    // render scene with shadow mapping
    glViewport(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glDepthMask(GL_FALSE); // Désactive l'écriture dans le depth buffer
    renderSkybox(shaderSkybox, VAO_SKY, cubemapTexture);
    glDepthMask(GL_TRUE);

    glUseProgram(shaderProgram);

    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), pConfig->nScreenAspectRatio, pConfig->nNearZ, pConfig->nFarZ);
    glm::mat4 view = glm::lookAt(glm::vec3(0.0,0.0,0.0), glm::vec3(0.0, 0.0, 0.0) + camera.Front, camera.Up);

    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(glGetUniformLocation(shaderProgram, "viewPos"), 1, glm::value_ptr(glm::vec3(0.0, 0.0, 0.0)));
    glUniform1f(glGetUniformLocation(shaderProgram, "gamma"), pConfig->nGamma);

    int shadowIndex = 0;
    for (int i = 0; i < nLights; i++) {
        const Light *pLight = gLightList[i];
        std::string base = "lights[" + std::to_string(i) + "]";
        glUniform3fv(glGetUniformLocation(shaderProgram, (base + ".position"  ).c_str()), 1, glm::value_ptr(pLight->position));
        glUniform3fv(glGetUniformLocation(shaderProgram, (base + ".direction" ).c_str()), 1, glm::value_ptr(pLight->direction));
        glUniform1i (glGetUniformLocation(shaderProgram, (base + ".lightType" ).c_str()),                  (pLight->type == POINT) ? 1 : 0);
        glUniform3fv(glGetUniformLocation(shaderProgram, (base + ".ambient"   ).c_str()), 1, glm::value_ptr(pLight->ambient));
        glUniform3fv(glGetUniformLocation(shaderProgram, (base + ".diffuse"   ).c_str()), 1, glm::value_ptr(pLight->diffuse));
        glUniform3fv(glGetUniformLocation(shaderProgram, (base + ".specular"  ).c_str()), 1, glm::value_ptr(pLight->specular));
        glUniform1f (glGetUniformLocation(shaderProgram, (base + ".distance"  ).c_str()),                   pLight->distance);
        glUniform1i (glGetUniformLocation(shaderProgram, (base + ".castshadow").c_str()),                   pLight->bCastsShadow ? 1 : 0);

        if (pLight->bCastsShadow) {

            std::string shadowSampler = "shadowMaps[" + std::to_string(shadowIndex) + "]";
            glActiveTexture(GL_TEXTURE0 + shadowIndex);
            glBindTexture(GL_TEXTURE_2D, pLight->depthMap);

            glUniformMatrix4fv(glGetUniformLocation(shaderProgram, (base + ".lightSpaceMatrix").c_str()), 1, GL_FALSE, glm::value_ptr( getLightSpaceMatrix(pLight) ));
            glUniform1i       (glGetUniformLocation(shaderProgram, (base + ".PCFSize"         ).c_str()), pLight->PCFSize);
            glUniform1i       (glGetUniformLocation(shaderProgram,                shadowSampler.c_str()), shadowIndex);
            glUniform1i       (glGetUniformLocation(shaderProgram, (base + ".shadowIndex"     ).c_str()), shadowIndex);

            shadowIndex++;
        }else {
            glUniform1i(glGetUniformLocation(shaderProgram, (base + ".shadowIndex").c_str()), -1);
        }
    }
    glUniform1i(glGetUniformLocation(shaderProgram, "numLights"), nLights);

    const int TextureIndex = shadowIndex;

    meshType = MESH_TYPE_OPAQUE_WITH_SHADOWS;
    pMeshes = &gMeshList[meshType];
    for (size_t i = 0; i < pMeshes->size(); i++) {
        Mesh *pMesh = (*pMeshes)[i];

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(glm::translate(pMesh->model, -camera.Position) ));
        glUniform4fv(glGetUniformLocation(shaderProgram, "mat.color"), 1, glm::value_ptr(pMesh->color));
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.shininess"), pMesh->shininess);
        glUniform1f(glGetUniformLocation(shaderProgram, "mat.ambianteLightMult"), pMesh->ambianteLightMult);
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 0);
        if (pMesh->enableTexture) {
            glActiveTexture(GL_TEXTURE0 + TextureIndex);
            glBindTexture(GL_TEXTURE_2D, pMesh->hTextureId);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.text"), TextureIndex);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 1);
        }
        glUniform1i(glGetUniformLocation(shaderProgram, "enableWind"), 0);
        glBindVertexArray(pMesh->VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(pMesh->vertices.size() / 3));
    }

    meshType = MESH_TYPE_OPAQUE_SANS_SHADOWS;
    pMeshes = &gMeshList[meshType];
    for (size_t i = 0; i < pMeshes->size(); i++) {
        Mesh *pMesh = (*pMeshes)[i];
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(glm::translate(pMesh->model, -camera.Position)));
        glUniform4fv(glGetUniformLocation(shaderProgram, "mat.color"), 1, glm::value_ptr(pMesh->color));
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.shininess"), pMesh->shininess);
        glUniform1f(glGetUniformLocation(shaderProgram, "mat.ambianteLightMult"), pMesh->ambianteLightMult);
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 0);
        if (pMesh->enableTexture) {
            glActiveTexture(GL_TEXTURE0 + TextureIndex);
            glBindTexture(GL_TEXTURE_2D, pMesh->hTextureId);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.text"), TextureIndex);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 1);
        }
        glUniform1i(glGetUniformLocation(shaderProgram, "enableWind"), 0);
        glBindVertexArray(pMesh->VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(pMesh->vertices.size() / 3));
    }

    meshType = MESH_TYPE_PLANT;
    pMeshes = &gMeshList[meshType];
    for (int i = 0; i < pMeshes->size(); i++) {
        Mesh *pMesh = (*pMeshes)[i];
        glUniform1i(glGetUniformLocation(shaderProgram, "enableWind"), 1);
        glUniform1f(glGetUniformLocation(shaderProgram, "time"), static_cast<GLfloat>(glfwGetTime()));
        glUniform1f(glGetUniformLocation(shaderProgram, "windStrength"), 0.4f);
        glUniform3f(glGetUniformLocation(shaderProgram, "windDirection"), 1.0f, 0.0f, 0.5f);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(glm::translate(pMesh->model, -camera.Position)));
        glUniform4fv(glGetUniformLocation(shaderProgram, "mat.color"), 1, glm::value_ptr(pMesh->color));
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.shininess"), pMesh->shininess);
        glUniform1f(glGetUniformLocation(shaderProgram, "mat.ambianteLightMult"), pMesh->ambianteLightMult);
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 0);
        if (pMesh->enableTexture) {
            glActiveTexture(GL_TEXTURE0 + TextureIndex);
            glBindTexture(GL_TEXTURE_2D, pMesh->hTextureId);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.text"), TextureIndex);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 1);
        }
        glBindVertexArray(pMesh->VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(pMesh->vertices.size() / 3));
    }


    glDepthMask(GL_FALSE);

    meshType = MESH_TYPE_TRANSPARENT_WITH_SHADOWS;
    pMeshes = &gMeshList[meshType];
    for (size_t i = 0; i < pMeshes->size(); i++) {
        Mesh *pMesh = (*pMeshes)[i];
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(glm::translate(pMesh->model, -camera.Position)));
        glUniform4fv(glGetUniformLocation(shaderProgram, "mat.color"), 1, glm::value_ptr(pMesh->color));
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.shininess"), pMesh->shininess);
        glUniform1f(glGetUniformLocation(shaderProgram, "mat.ambianteLightMult"), pMesh->ambianteLightMult);
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 0);
        if (pMesh->enableTexture) {
            glActiveTexture(GL_TEXTURE0 + TextureIndex);
            glBindTexture(GL_TEXTURE_2D, pMesh->hTextureId);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.text"), TextureIndex);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 1);
        }
        glUniform1i(glGetUniformLocation(shaderProgram, "enableWind"), 0);
        glBindVertexArray(pMesh->VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(pMesh->vertices.size() / 3));
    }

    meshType = MESH_TYPE_TRANSPARENT_SANS_SHADOWS;
    pMeshes = &gMeshList[meshType];
    for (int i = 0; i < pMeshes->size(); i++) {
        Mesh *pMesh = (*pMeshes)[i];
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(glm::translate(pMesh->model, -camera.Position)));
        glUniform4fv(glGetUniformLocation(shaderProgram, "mat.color"), 1, glm::value_ptr(pMesh->color));
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.shininess"), pMesh->shininess);
        glUniform1f(glGetUniformLocation(shaderProgram, "mat.ambianteLightMult"), pMesh->ambianteLightMult);
        glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 0);
        if (pMesh->enableTexture) {
            glActiveTexture(GL_TEXTURE0 + TextureIndex);
            glBindTexture(GL_TEXTURE_2D, pMesh->hTextureId);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.text"), TextureIndex);
            glUniform1i(glGetUniformLocation(shaderProgram, "mat.enableTexture"), 1);
        }
        glUniform1i(glGetUniformLocation(shaderProgram, "enableWind"), 0);
        glBindVertexArray(pMesh->VAO);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(pMesh->vertices.size() / 3));
    }
    glDepthMask(GL_TRUE);

    //---BOX LIGHT---
    glUseProgram(shaderLight);
    bool renderBoxLight = false; // DEBUG
    if (renderBoxLight) {
        for (int i = 0; i < nLights; i++) {
            Light *pLight = gLightList[i];

            glm::vec3 boxPos = (pLight->type == POINT) ? pLight->position : glm::vec3(0.0, 0.0, 0.0) + glm::float32(4.0)*glm::normalize(pLight->direction);
            glm::mat4 modelLight = glm::mat4(glm::translate(glm::mat4(1.0f), boxPos));
            modelLight = glm::scale(modelLight, glm::vec3(0.1f));

            glUniformMatrix4fv(glGetUniformLocation(shaderLight, "model"     ), 1, GL_FALSE, glm::value_ptr(modelLight));
            glUniformMatrix4fv(glGetUniformLocation(shaderLight, "view"      ), 1, GL_FALSE, glm::value_ptr(view));
            glUniformMatrix4fv(glGetUniformLocation(shaderLight, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
            glUniform4fv      (glGetUniformLocation(shaderLight, "color"     ), 1,           glm::value_ptr(glm::vec4(pLight->color, 0.9f)));

            glBindVertexArray(VAO_LIGHT);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }
    }

    //render block target : //re use same thing as light
    //glUseProgram(shaderLight);
    if (pConfig->bRenderUI) {
        glUniformMatrix4fv(glGetUniformLocation(shaderLight, "model"), 1, GL_FALSE, glm::value_ptr(glm::scale(glm::mat4(glm::translate(glm::mat4(1.0f), camera.PlayerBlockTarget + glm::vec3(0.5, 0.5, 0.5) - camera.Position)), glm::vec3(0.505f))));
        glUniformMatrix4fv(glGetUniformLocation(shaderLight, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderLight, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform4fv(glGetUniformLocation(shaderLight, "color"), 1, glm::value_ptr(glm::vec4(1.0,1.0,1.0, 0.10f)));
        glBindVertexArray(VAO_LIGHT);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    //color view
    glClear(GL_DEPTH_BUFFER_BIT);
    glDepthMask(GL_FALSE);
    glm::vec3 boxPos = glm::vec3(0.0, 0.0, 0.0) + camera.Front * glm::float32(0.15);
    glm::mat4 billboardMatrix = glm::inverse(glm::lookAt(boxPos, glm::vec3(0.0, 0.0, 0.0), camera.Up));
    glm::mat4 modelMatrix = billboardMatrix * glm::scale(glm::mat4(1.0f), glm::vec3(0.1f));

    glUniformMatrix4fv(glGetUniformLocation(shaderLight, "model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));
    glUniformMatrix4fv(glGetUniformLocation(shaderLight, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shaderLight, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform4fv(glGetUniformLocation(shaderLight, "color"), 1, glm::value_ptr(camera.colorOverlay));
    glBindVertexArray(VAO_LIGHT);
    glDrawArrays(GL_TRIANGLES, 0, 36);

    //cube pointeur GUI
    if (pConfig->bRenderUI) {
        boxPos = glm::vec3(0.0, 0.0, 0.0) + camera.Front * glm::float32(0.1);
        billboardMatrix = glm::inverse(glm::lookAt(boxPos, glm::vec3(0.0, 0.0, 0.0), camera.Up));
        modelMatrix = billboardMatrix * glm::scale(glm::mat4(1.0f), glm::vec3(0.0007f));

        glUniformMatrix4fv(glGetUniformLocation(shaderLight, "model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));
        glUniformMatrix4fv(glGetUniformLocation(shaderLight, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderLight, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform4fv(glGetUniformLocation(shaderLight, "color"), 1, glm::value_ptr(glm::vec4(1.0, 1.0, 1.0, 1.0f)));
        glBindVertexArray(VAO_LIGHT);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
    glDepthMask(GL_TRUE);

    glfwSwapBuffers(window);
    glfwPollEvents();
    pConfig->nFrameCounter++;
}

glm::mat4 getLightSpaceMatrix(const Light* l) {

    glm::mat4 lightProjection;
    glm::mat4 lightView;

    if (l->type == DIRECTIONAL) {
        lightProjection = glm::ortho(-l->width, l->width, -l->width, l->width, l->near_plane, l->far_plane);
        lightView = glm::lookAt(-glm::fract(camera.Position*2.0f) / 2.0f, -glm::fract(camera.Position * 2.0f)/2.0f - l->direction, glm::vec3(0.0f, 1.0f, 0.0f));
    }
    else {
        lightProjection = glm::perspective(l->fov, l->aspectRatio, l->near_plane, l->far_plane);
        lightView = glm::lookAt(l->position, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    }

    return lightProjection * lightView;
}

unsigned int setupLightVAO() {
    float LightVertices[] = {
        // positions          
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f
    };

    unsigned int VBO_LIGHT, VAO_LIGHT;
    glGenVertexArrays(1, &VAO_LIGHT);
    glGenBuffers(1, &VBO_LIGHT);

    glBindVertexArray(VAO_LIGHT);

    glBindBuffer(GL_ARRAY_BUFFER, VBO_LIGHT);
    glBufferData(GL_ARRAY_BUFFER, sizeof(LightVertices), LightVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    return VAO_LIGHT;
}

unsigned int setupSkyboxVAO() {
    float skyboxVertices[] = {
        // positions          
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f
    };

    unsigned int VBO_SKY, VAO_SKY;
    glGenVertexArrays(1, &VAO_SKY);
    glGenBuffers(1, &VBO_SKY);

    glBindVertexArray(VAO_SKY);

    glBindBuffer(GL_ARRAY_BUFFER, VBO_SKY);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), skyboxVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    return VAO_SKY;
}

void renderSkybox(unsigned int shader, unsigned int VAO, unsigned int cubemapTexture) {
    RenderConfig_t *pConfig = &camera.RenderConfig;

    glDepthFunc(GL_LEQUAL);  // change la fonction de profondeur pour que la skybox passe le test quand z=1.0
    glUseProgram(shader);
    glm::mat4 view_skybox = glm::mat4(glm::mat3(camera.GetViewMatrix())); // Supprime la translation pour que la skybox ne bouge pas avec la cam�ra
    glm::mat4 projection_skybox = glm::perspective(glm::radians(camera.Zoom), pConfig->nScreenAspectRatio, pConfig->nSkyboxNearZ, pConfig->nSkyboxFarZ);

    glUniformMatrix4fv(glGetUniformLocation(shader, "view"), 1, GL_FALSE, glm::value_ptr(view_skybox));
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, glm::value_ptr(projection_skybox));

    // Lier la texture du cubemap
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glDepthFunc(GL_LESS); //fonction de profondeur par defaut
}

#if 0
std::vector<float> addNormals(const std::vector<float>& verts) {
    std::vector<float> interleaved;
    interleaved.reserve(verts.size() / 3 * 6); // 3 pos + 3 normal per vertex

    for (size_t i = 0; i < verts.size(); i += 9) {
        glm::vec3 v0(verts[i], verts[i + 1], verts[i + 2]);
        glm::vec3 v1(verts[i + 3], verts[i + 4], verts[i + 5]);
        glm::vec3 v2(verts[i + 6], verts[i + 7], verts[i + 8]);

        glm::vec3 edge1 = v1 - v0;
        glm::vec3 edge2 = v2 - v0;
        glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));

        // Append each vertex followed by the normal
        for (int j = 0; j < 3; ++j) {
            glm::vec3 v(verts[i + j * 3], verts[i + j * 3 + 1], verts[i + j * 3 + 2]);
            interleaved.push_back(v.x);
            interleaved.push_back(v.y);
            interleaved.push_back(v.z);

            interleaved.push_back(normal.x);
            interleaved.push_back(normal.y);
            interleaved.push_back(normal.z);
        }
    }

    return interleaved;
}
#endif

unsigned int loadCubemap(std::vector<std::string> faces)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++)
    {
        unsigned char* data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data){
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
                0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data
            );
            stbi_image_free(data);
        }else{
            std::cout << "Cubemap texture failed to load at path: " << faces[i] << std::endl;
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return textureID;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    camera.RenderConfig.UpdateScreenAspectRatio( width, height );
}

int InitGLFW(GLFWwindow*& window, const char * nom) {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); 

    window = glfwCreateWindow( camera.RenderConfig.nScreenWidth, camera.RenderConfig.nScreenHeight, nom, NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    camera.RenderConfig.UpdateScreenAspectRatio( camera.RenderConfig.nScreenWidth, camera.RenderConfig.nScreenHeight );

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    if (glewInit() != GLEW_OK) {
        std::cerr << "Erreur lors de l'initialisation de GLEW" << std::endl;
        return -1;
    }

    return 0;
}

void processInput(GLFWwindow* window){
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);


    camera.leftPressed = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
    camera.rightPressed = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
    camera.upPressed = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    camera.downPressed = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
    camera.forwardPressed = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
    camera.backwardPressed = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;

    camera.spacePressed = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;

    camera.leftMousePressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    camera.rightMousePressed = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;

    camera.key1Pressed = (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS);
    camera.key2Pressed = (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS);
    camera.key3Pressed = (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS);
    camera.key4Pressed = (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS);
    camera.key5Pressed = (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS);
    camera.key6Pressed = (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS);
    camera.key7Pressed = (glfwGetKey(window, GLFW_KEY_7) == GLFW_PRESS);
    camera.key8Pressed = (glfwGetKey(window, GLFW_KEY_8) == GLFW_PRESS);
    camera.key9Pressed = (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS);
    camera.key0Pressed = (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS);

    camera.tabPressed = (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS);
    camera.flyPressed = (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS);
    camera.walkPressed = (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS);

    camera.arrowUpPressed = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;
    camera.arrowDownPressed = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;
    camera.arrowLeftPressed = glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
    camera.arrowRightPressed = glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;

    static bool oPrevPressed = false;
    static bool pPrevPressed = false;

    bool oCurrentPressed = glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS;
    bool pCurrentPressed = glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS;
    if (oCurrentPressed && !oPrevPressed) {
        camera.MovementSpeed /= 2.0f;
    }
    if (pCurrentPressed && !pPrevPressed) {
        camera.MovementSpeed *= 2.0f;
    }
    oPrevPressed = oCurrentPressed;
    pPrevPressed = pCurrentPressed;

    static bool lPrevPressed = false;
    static bool kPrevPressed = false;
    bool lCurrentPressed = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;
    bool kCurrentPressed = glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS;
    if (lCurrentPressed && !lPrevPressed) {
        camera.ChunkRenderDistance = std::min( camera.ChunkRenderDistance + 1, 256 );
        camera.ChunkUnloadDistance = camera.ChunkRenderDistance + 2;
        printf( "Chunk Render Distance: %d\n", camera.ChunkRenderDistance );
    }
    if (kCurrentPressed && !kPrevPressed) {
        camera.ChunkRenderDistance = std::max( camera.ChunkRenderDistance - 1, 2 );
        camera.ChunkUnloadDistance = camera.ChunkRenderDistance + 2;
        printf( "Chunk Render Distance: %d\n", camera.ChunkRenderDistance );
    }
    lPrevPressed = lCurrentPressed;
    kPrevPressed = kCurrentPressed;

    static bool nPrevPressed = false;
    bool nCurrentPressed = glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS;
    if (nCurrentPressed && !nPrevPressed) {
        camera.RenderConfig.bRenderUI = !camera.RenderConfig.bRenderUI;
    }
    nPrevPressed = nCurrentPressed;
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn){
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (camera.bMouseIsFirstPosition){
        camera.lastX = xpos;
        camera.lastY = ypos;
        camera.bMouseIsFirstPosition = false;
    }

    float xoffset = xpos         - camera.lastX;
    float yoffset = camera.bMousePlayerLookInvertY
                  ? ypos         - camera.lastY
                  : camera.lastY - ypos;         // reversed since y-coordinates go from bottom to top

    camera.lastX = xpos;
    camera.lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset){
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

char* charger_shader(const char* filePath) {
    std::ifstream shaderFile(filePath);
    if (!shaderFile.is_open()) {
        std::cerr << "Erreur : impossible d'ouvrir le fichier shader " << filePath << std::endl;
        return nullptr;
    }

    std::stringstream buffer;
    buffer << shaderFile.rdbuf();
    std::string shaderCode = buffer.str();

    char* shaderSource = new char[shaderCode.size() + 1];
    std::copy(shaderCode.begin(), shaderCode.end(), shaderSource);
    shaderSource[shaderCode.size()] = '\0'; // Terminaison avec '\0'

    return shaderSource;
}

unsigned int ShaderLoader(const char* VertexShader, const char* FragmentShader) {
    char infoLog[512];
    int success;

    // --- VERTEX SHADER ---
    char* vertexShaderSource = charger_shader(VertexShader);
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cerr << "Erreur compilation VERTEX shader (" << VertexShader << "):\n" << infoLog << std::endl;
    }

    // --- FRAGMENT SHADER ---
    char* fragmentShaderSource = charger_shader(FragmentShader);
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cerr << "Erreur compilation FRAGMENT shader (" << FragmentShader << "):\n" << infoLog << std::endl;
    }

    // --- SHADER PROGRAM ---
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cerr << "Erreur linkage du shader program:\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

bool shouldCloseTheApp() {
    return !glfwWindowShouldClose(window);
}

std::vector<float> computeNormals(const std::vector<float>& verts) {
    std::vector<float> normals(verts.size(), 0.0f);

    for (size_t i = 0; i < verts.size(); i += 9) {
        glm::vec3 v0(verts[i], verts[i + 1], verts[i + 2]);
        glm::vec3 v1(verts[i + 3], verts[i + 4], verts[i + 5]);
        glm::vec3 v2(verts[i + 6], verts[i + 7], verts[i + 8]);

        glm::vec3 edge1 = v1 - v0;
        glm::vec3 edge2 = v2 - v0;
        glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));

        for (int j = 0; j < 3; ++j) {
            normals[i + j * 3 + 0] = normal.x;
            normals[i + j * 3 + 1] = normal.y;
            normals[i + j * 3 + 2] = normal.z;
        }
    }

    return normals;
}

std::vector<float> computeNormalsTexture(const std::vector<float>& verts) {
    std::vector<float> normals(verts.size()*3/5, 0.0f);

    for (size_t i = 0; i < verts.size(); i += 15) {
        glm::vec3 v0(verts[i], verts[i + 1], verts[i + 2]);
        glm::vec3 v1(verts[i + 3 + 2], verts[i + 4 + 2], verts[i + 5 + 2]);
        glm::vec3 v2(verts[i + 6 + 4], verts[i + 7 + 4], verts[i + 8 + 4]);

        glm::vec3 edge1 = v1 - v0;
        glm::vec3 edge2 = v2 - v0;
        glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));

        for (int j = 0; j < 3; ++j) {
            normals[i * 9 / 15 + j * 3 + 0] = normal.x;
            normals[i * 9 / 15 + j * 3 + 1] = normal.y;
            normals[i * 9 / 15 + j * 3 + 2] = normal.z;
        }
    }

    return normals;
}

GLFWwindow* getwindow() {
    return window;
}

void Scene_AddLightPtr(Light *pLight) {
    gLightList.push_back(pLight);
}