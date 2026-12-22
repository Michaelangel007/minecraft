#pragma once

#ifndef CAMERA_H
#define CAMERA_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "chunk.h"

// Defines several possible options for camera movement. Used as abstraction to stay away from window-system specific input methods
enum Camera_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN
};

// Default camera values
const float YAW = -90.0f;
const float PITCH = 0.0f;
const float SPEED = 60.0f;
const float SENSITIVITY = 0.05f;
const float ZOOM = 90.0f;

struct RenderConfig_t
{
    // TODO: Oddball resolution. Should default to 16:9 like 1280x720 or 1920x1080 (need Alt-Enter)
    unsigned int nScreenWidth = 1000;
    unsigned int nScreenHeight = 800;
    float        nScreenAspectRatio = 1.0;
    float        nNearZ =   0.01f;
    float        nFarZ  = 600.f;

    float        nSkyboxNearZ =   0.1f;
    float        nSkyboxFarZ  = 100.0f;

    int   nFrameCounter = 0;
    float nGamma = 1.0;
    bool  bRenderUI = true;

    // Shadows
    int nNumFramesShadowsAmortized = 1; //min 1, max =~ 2

    void UpdateScreenAspectRatio(const int& width, const int& height) {
        nScreenWidth  = width;
        nScreenHeight = height;

        float nWidth  = static_cast<float>( width  );
        float nHeight = static_cast<float>( height );
        nScreenAspectRatio = nWidth / nHeight;
    }
};

struct RenderStats_t
{
    bool bReady = false;

    // This Frame
    double nGameFrame_NextTimeStamp = 0.0;
    double nGameFrame_PrevTimeStamp = 0.0;
    double nGameFrame_DeltaSeconds  = 0.0;

    double nRenderFrame_NextTimeStamp = 0.0;
    double nRenderFrame_PrevTimeStamp = 0.0;
    double nRenderFrame_DeltaSeconds  = 0.0;

    // History
    int   nNumKeptFrames = 60;
    int   nMaxFrames;
    float nMinFPS;
    float nAvgFPS;
    std::vector<float> aHistoryFrameTimesMS;
    std::vector<float> aHistoryFramesPerSecond;

    void AddGameFrameTime() {
        nGameFrame_NextTimeStamp = glfwGetTime();
        nGameFrame_DeltaSeconds  = nGameFrame_NextTimeStamp - nGameFrame_PrevTimeStamp;
        nGameFrame_NextTimeStamp = nGameFrame_NextTimeStamp;
    }

    void AddRenderFrameTime() {
        nRenderFrame_NextTimeStamp = glfwGetTime();
        nRenderFrame_DeltaSeconds  = nRenderFrame_NextTimeStamp - nRenderFrame_PrevTimeStamp;
        nRenderFrame_PrevTimeStamp = nRenderFrame_NextTimeStamp;

        const float nDeltaSeconds = static_cast<float>(nRenderFrame_DeltaSeconds);

        aHistoryFrameTimesMS   .push_back( 1000.f * nDeltaSeconds );
        aHistoryFramesPerSecond.push_back(   1.0f / nDeltaSeconds );
    }

    void UpdateRenderStats(const int nMaxFrameEntries) {
        const float nFrames  = static_cast<float>(aHistoryFramesPerSecond.size());

        if (nFrames >= nMaxFrameEntries) {
            float nTotalFPS = 0.0f;
            float nMinFPS  = std::numeric_limits<float>::max();

            for (const auto& nFPS : aHistoryFramesPerSecond) {
                nTotalFPS += nFPS;
                if (nFPS < nMinFPS) {
                    nMinFPS = nFPS;
                }
            }
            float nAvgFPS = nTotalFPS / nFrames;

            this->nMinFPS = nMinFPS;
            this->nAvgFPS = nAvgFPS;

            aHistoryFrameTimesMS   .clear();
            aHistoryFramesPerSecond.clear();
bReady = true;
        }
    }
};

struct UIConfig_t
{
//  glm::vec4 vColorSelectedBlockOverlay = glm::vec4(1.0, 1.0, 1.0, 0.1); // transparent white
//  glm::vec4 vColorCrosshairs           = glm::vec4(1.0, 1.0, 1.0, 1.0);
    glm::vec4 vColorSelectedBlockOverlay = glm::vec4(0.5, 0.7, 1.0, 0.5); // blueprint periwinkle-leaning sky blue  #7FB3FF #80B3FF
    glm::vec4 vColorCrosshairs           = glm::vec4(1.0, 0.1, 0.1, 1.0); // red
};

struct WorldConfig_t
{
    int nOceanHeight = 25;
    int nTerrainSeed = 1;
};

// An abstract camera class that processes input and calculates the corresponding Euler Angles, Vectors and Matrices for use in OpenGL
class Camera
{
public:
    RenderConfig_t RenderConfig;
    RenderStats_t  RenderStats;
    UIConfig_t     UIConfig;
    WorldConfig_t  WorldConfig;

    // camera Attributes
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;
    glm::vec3 WorldForward;
    // euler Angles
    float Yaw;
    float Pitch;
    // camera options
    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;
    float Yspeed;//for falling

    // Player Mouse Input
    bool  bMouseIsFirstPosition = true;//set mouse coordinate to origine on first click
    bool  bMousePlayerLookInvertY = false;
    float lastX = 0.0f; // nScreenWidth / 2.0f;
    float lastY = 0.0f; // nScreenHeight / 2.0f;

    // Player Block Selection
    glm::vec3  PlayerBlockTarget = glm::vec3(0.0,0.0,0.0);

    // Player Position
    glm::ivec3 PlayerChunkPosition; // chunk coordinate
    glm::ivec3 PlayerInChunkOffset; // position within a chunk
    ChunkKey   PlayerChunkKey;

    int ChunkRenderDistance = 10; // distance to render chunks
    int ChunkUnloadDistance = 11; // distance to unload chunks

    int TextureAtlasTilesDimension = 8; // Tiles in Texture Atlas
    float OneOverTextureAtlasTilesDimension = 1.f/ 8.f;

    bool leftMousePressed = false;
    bool rightMousePressed = false;
    bool key1Pressed = false;
    bool key2Pressed = false;
    bool key3Pressed = false;
    bool key4Pressed = false;
    bool key5Pressed = false;
    bool key6Pressed = false;
    bool key7Pressed = false;
    bool key8Pressed = false;
    bool key9Pressed = false;
    bool key0Pressed = false;

    bool leftPressed = false;
    bool rightPressed = false;
    bool upPressed = false;
    bool downPressed = false;
    bool forwardPressed = false;
    bool backwardPressed = false;

	bool tabPressed = false;
    bool flyPressed = false;
	bool walkPressed = false;

    bool spacePressed = false;

    bool arrowUpPressed = false;
    bool arrowDownPressed = false;
    bool arrowLeftPressed = false;
    bool arrowRightPressed = false;

	glm::vec4 colorOverlay = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f);

    // constructor with vectors
    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), float yaw = YAW, float pitch = PITCH) : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED), MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        Position = position;
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }
    // constructor with scalar values
    Camera(float posX, float posY, float posZ, float upX, float upY, float upZ, float yaw, float pitch) : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED), MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        Position = glm::vec3(posX, posY, posZ);
        WorldUp = glm::vec3(upX, upY, upZ);
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }

    // returns the view matrix calculated using Euler Angles and the LookAt Matrix
    glm::mat4 GetViewMatrix()
    {
        return glm::lookAt(Position, Position + Front, Up);
    }

    // processes input received from any keyboard-like input system. Accepts input parameter in the form of camera defined ENUM (to abstract it from windowing systems)
    void ProcessKeyboard(Camera_Movement direction, float deltaTime)
    {
        float velocity = MovementSpeed * deltaTime;
        if (direction == FORWARD)
            Position += Front * velocity;
        if (direction == BACKWARD)
            Position -= Front * velocity;
        if (direction == LEFT)
            Position -= Right * velocity;
        if (direction == RIGHT)
            Position += Right * velocity;
        if (direction == UP)
            Position += Up * velocity;
        if (direction == DOWN)
            Position -= Up * velocity;
    }

    // processes input received from a mouse input system. Expects the offset value in both the x and y direction.
    void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true)
    {
        xoffset *= MouseSensitivity;
        yoffset *= MouseSensitivity;

        Yaw += xoffset;
        Pitch += yoffset;

        // make sure that when pitch is out of bounds, screen doesn't get flipped
        if (constrainPitch)
        {
            if (Pitch > 90.0f)
                Pitch = 90.0f;
            if (Pitch < -90.0f)
                Pitch = -90.0f;
        }

        // update Front, Right and Up Vectors using the updated Euler angles
        updateCameraVectors();
    }

    // processes input received from a mouse scroll-wheel event. Only requires input on the vertical wheel-axis
    void ProcessMouseScroll(float yoffset)
    {
        Zoom -= (float)yoffset;
        if (Zoom < 1.0f)
            Zoom = 1.0f;
        if (Zoom > 90.0f)
            Zoom = 90.0f;
    }

private:
    // calculates the front vector from the Camera's (updated) Euler Angles
    void updateCameraVectors()
    {
        // calculate the new Front vector
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        Front = glm::normalize(front);
        // also re-calculate the Right and Up vector
        Right = glm::vec3(-sin(glm::radians(Yaw)), 0.0, cos(glm::radians(Yaw)));
        Up = glm::normalize(glm::cross(Right, Front));

        // When looking straight up/down we DON'T want the forward vector to be <0,-1,0>
        // which results in zero distance in the XZ plane.
        //     WorldForward = glm::normalize(glm::cross(camera.Up,camera.Right));
        // We instead mirror Minecraft's movement system which completely ignores pitch.
        WorldForward = glm::vec3(cos(glm::radians(Yaw)), 0.0, sin(glm::radians(Yaw))); // OPTIMIZATION: Don't need normalize()
    }
};

extern Camera camera;

#endif