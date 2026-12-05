#pragma once

#ifndef RENDER_HPP
#define RENDER_HPP

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>

#include "camera.h"
#include "light.h"

// Forward declarations des classes utilisées
class Camera;
struct Mesh;

// Variables globales externes
extern GLFWwindow* window;

// Fonctions d'initialisation
int InitGLFW(GLFWwindow*& window, const char* nom);
void SetupRender(const char* nom, Camera* cam);
void terminateRender();

// Fonctions de rendu
void renderScene();
void renderSkybox(unsigned int shader, unsigned int VAO, unsigned int cubemapTexture);

// Gestion des entrées
void processInput(GLFWwindow* window);

// Utilitaires
char* charger_shader(const char* filePath);
unsigned int ShaderLoader(const char* VertexShader, const char* FragmentShader);
std::vector<float> addNormals(const std::vector<float>& verts);

// Setup des objets
void setMeshTextureFile(Mesh* mesh,const char* path);
Mesh* setupMeshTexture(std::vector<float> vertices, const glm::vec3& position, bool transp, bool shadow, bool plant);
void deleteMesh(Mesh* mesh);
void updateMeshTexture(Mesh* mesh, std::vector<float> vertices);
void setMeshPosition(Mesh* mesh, const glm::vec3& position);
void setMeshColor(Mesh* mesh, const glm::vec4& color);
void setMeshShininess(Mesh* mesh, int shininess);
void setMeshAmbianteLightMult(Mesh* mesh, float ambianteLightMult);
unsigned int setupSkyboxVAO();
unsigned int setupLightVAO();


// Gestion de la fenêtre
bool shouldCloseTheApp();

std::vector<float> computeNormals(const std::vector<float>& verts);
std::vector<float> computeNormalsTexture(const std::vector<float>& verts);
void calculerEtAfficherMoyenneFPS(float fps, int tailleMax);

GLFWwindow* getwindow();

void Scene_AddLightPtr(Light* pLight);

#endif // RENDER_HPP