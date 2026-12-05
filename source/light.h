#pragma once

struct Light;

enum LightType_e {
    DIRECTIONAL,
    POINT
};

struct Light {
    LightType_e type;
    glm::vec3   position;
    glm::vec3   direction;
    glm::vec3   color;
    glm::vec3   ambient;
    glm::vec3   diffuse;
    glm::vec3   specular;
    float       distance;
    float       intensity;

    bool         bCastsShadow;
    unsigned int depthMapFBO;
    unsigned int depthMap;
    unsigned int shadowWidth, shadowHeight;
    float        near_plane;
    float        far_plane;
    float        width;//ortho
    float        fov;//perspective
    float        aspectRatio;//perspective
    unsigned int PCFSize;
};

//setup des lights
Light* createLight(
    LightType_e type = POINT,
    bool castShadow = false,
    const glm::vec3& position = glm::vec3(4.0f, 5.0f, 1.0f),
    const glm::vec3& direction = glm::vec3(2.0f, 5.0f, 1.0f),
    const glm::vec3& color = glm::vec3(1.0f, 1.0f, 1.0f),
    float intensity = 1.0f,
    float distance = -1.0f
);
void setLightColor(Light* light, const glm::vec3& color);
void setLightPosition(Light* light, const glm::vec3& position);
void setLightDirection(Light* light, const glm::vec3& direction);
void setLightDistance(Light* light, float distance);
void setLightCastShadow(Light* light, bool castShadow);
void setLightIntensity(Light* light, float intensity);

void setupLightShadow(Light* l);
glm::mat4 getLightSpaceMatrix(const Light* l);

