#include <GL/glew.h>
//#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "light.h"
#include "render.hpp"

Light* createLight(
    LightType_e type,
    bool  castShadow,
    const glm::vec3& position,
    const glm::vec3& direction,
    const glm::vec3& color,
    float intensity,
    float distance
) {
    Light* light = new Light();
    light->type = type;
    light->position = position;
    light->direction = direction;
    light->color = color;
    light->intensity = intensity;
    light->ambient = color*intensity;
    light->diffuse = color * intensity;
    light->specular = color * intensity;
    light->bCastsShadow = castShadow;
    light->distance = distance;

    if (light->type == POINT) {
        light->near_plane = 0.1f;
        light->far_plane = 25.0f;
        light->shadowWidth = 2048;
        light->shadowHeight = 2048;
        light->PCFSize = 1;
        light->aspectRatio = 1.0f;
        light->fov = glm::radians(90.0f);
    }
    else {
        light->near_plane = -80.0;
        light->far_plane = 50.0;
        light->shadowWidth = 3000;
        light->shadowHeight = 3000;
        light->PCFSize = 3;
        light->width = 35.0;
    }

    if (light->bCastsShadow) {
        setupLightShadow(light);
    }

    Scene_AddLightPtr(light);
    return light;
}

void setLightColor(Light* light, const glm::vec3& color) {
    if (light == nullptr) return;
    light->color = color;
    light->ambient = color * light->intensity;
    light->diffuse = color * light->intensity;
    light->specular = color * light->intensity;
}

void setLightPosition(Light* light, const glm::vec3& position) {
    if (light == nullptr) return;
    light->position = position;
}

void setLightDirection(Light* light, const glm::vec3& direction) {
    if (light == nullptr) return;
    light->direction = direction;
}

void setLightDistance(Light* light, float distance) {
    if (light == nullptr) return;
    light->distance = distance;
}

void setLightCastShadow(Light* light, bool castShadow) {
    if (light == nullptr) return;
    if (castShadow && !light->bCastsShadow) {
        light->bCastsShadow = true;
        setupLightShadow(light);
    }else if (!castShadow && light->bCastsShadow) {
        light->bCastsShadow = false;
    }
}

void setLightIntensity(Light* light, float intensity) {
    if (light == nullptr) return;
    light->intensity = intensity;
    light->ambient = light->color * intensity;
    light->diffuse = light->color * intensity;
    light->specular = light->color * intensity;
}

void setupLightShadow(Light* l) {
    glGenFramebuffers(1, &(l->depthMapFBO));
    glGenTextures(1, &(l->depthMap));
    glBindTexture(GL_TEXTURE_2D, l->depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, l->shadowWidth, l->shadowHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, l->depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, l->depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

