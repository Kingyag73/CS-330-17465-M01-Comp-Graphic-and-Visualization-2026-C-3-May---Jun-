///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"
#include "ShaderManager.h"
#include "ShapeMeshes.h"

#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <glm/gtx/transform.hpp>

namespace
{
    const char* g_ModelName = "model";
    const char* g_ColorValueName = "objectColor";
    const char* g_TextureValueName = "objectTexture";
    const char* g_UseTextureName = "bUseTexture";
    const char* g_UseLightingName = "bUseLighting";
}

// Constructor
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
    m_pShaderManager = pShaderManager;
    m_basicMeshes = new ShapeMeshes();
    m_loadedTextures = 0;
}

// Destructor
SceneManager::~SceneManager()
{
    DestroyGLTextures();

    delete m_basicMeshes;
    m_basicMeshes = nullptr;

    m_pShaderManager = nullptr;
}

void SceneManager::SetupLights()
{
    // Directional light (sun)
    m_pShaderManager->setVec3Value(
        "directionalLight.direction",
        glm::vec3(-0.5f, -1.0f, -0.5f));

    m_pShaderManager->setVec3Value(
        "directionalLight.ambient",
        glm::vec3(1.0f));

    m_pShaderManager->setVec3Value(
        "directionalLight.diffuse",
        glm::vec3(0.8f));

    m_pShaderManager->setVec3Value(
        "directionalLight.specular",
        glm::vec3(1.0f));


    // Activate directional light
    m_pShaderManager->setIntValue(
        "directionalLight.bActive",
        true);


    // Point light (colored)
    m_pShaderManager->setVec3Value(
        "pointLights[0].position",
        glm::vec3(0.0f, 6.0f, 5.0f));

    m_pShaderManager->setVec3Value(
        "pointLights[0].ambient",
        glm::vec3(0.1f, 0.1f, 0.05f));

    m_pShaderManager->setVec3Value(
        "pointLights[0].diffuse",
        glm::vec3(1.0f, 0.8f, 0.3f));

    m_pShaderManager->setVec3Value(
        "pointLights[0].specular",
        glm::vec3(1.0f));

    m_pShaderManager->setIntValue(
        "pointLights[0].bActive",
        true);
}

// Load texture
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
    int width = 0;
    int height = 0;
    int colorChannels = 0;
    GLuint textureID = 0;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* image = stbi_load(filename, &width, &height, &colorChannels, 0);

    if (!image)
    {
        std::cout << "Failed to load texture: " << filename << std::endl;
        return false;
    }

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLenum format = (colorChannels == 4) ? GL_RGBA : GL_RGB;

    glTexImage2D(GL_TEXTURE_2D,
        0,
        format,
        width,
        height,
        0,
        format,
        GL_UNSIGNED_BYTE,
        image);

    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(image);
    glBindTexture(GL_TEXTURE_2D, 0);

    m_textureIDs.push_back({ textureID, tag });
    m_loadedTextures++;

    return true;
}

// Bind textures
void SceneManager::BindGLTextures()
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
    }
}

// Destroy textures
void SceneManager::DestroyGLTextures()
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        glDeleteTextures(1, &m_textureIDs[i].ID);
    }

    m_textureIDs.clear();
    m_loadedTextures = 0;
}

// Find texture slot
int SceneManager::FindTextureSlot(std::string tag)
{
    for (int i = 0; i < m_loadedTextures; i++)
    {
        if (m_textureIDs[i].tag == tag)
            return i;
    }
    return -1;
}

// Find material by tag
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
    for (int i = 0; i < m_objectMaterials.size(); i++)
    {
        if (m_objectMaterials[i].tag == tag)
        {
            material = m_objectMaterials[i];
            return true;
        }
    }

    return false;
}

// Transform helper
void SceneManager::SetTransformations(
    glm::vec3 scaleXYZ,
    float XrotationDegrees,
    float YrotationDegrees,
    float ZrotationDegrees,
    glm::vec3 positionXYZ)
{
    glm::mat4 model;

    glm::mat4 scale = glm::scale(scaleXYZ);
    glm::mat4 rotX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1, 0, 0));
    glm::mat4 rotY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0, 1, 0));
    glm::mat4 rotZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0, 0, 1));
    glm::mat4 trans = glm::translate(positionXYZ);

    model = trans * rotZ * rotY * rotX * scale;

    m_pShaderManager->setMat4Value(g_ModelName, model);
}

// Use texture
void SceneManager::SetShaderTexture(std::string textureTag)
{
    m_pShaderManager->setIntValue(g_UseTextureName, true);

    int slot = FindTextureSlot(textureTag);
    m_pShaderManager->setSampler2DValue(g_TextureValueName, slot);
}

// UV tiling (IMPORTANT for rubric)
void SceneManager::SetTextureUVScale(float u, float v)
{
    m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
}

// Color fallback
void SceneManager::SetShaderColor(float r, float g, float b, float a)
{
    glm::vec4 color(r, g, b, a);

    m_pShaderManager->setIntValue(g_UseTextureName, false);
    m_pShaderManager->setVec4Value(g_ColorValueName, color);
}

void SceneManager::SetShaderMaterial(std::string materialTag)
{
    OBJECT_MATERIAL material;

    if (FindMaterial(materialTag, material))
    {
        m_pShaderManager->setVec3Value(
            "material.diffuseColor",
            material.diffuseColor);

        m_pShaderManager->setVec3Value(
            "material.specularColor",
            material.specularColor);

        m_pShaderManager->setFloatValue(
            "material.shininess",
            material.shininess);
    }
}

// =========================
// SCENE SETUP
// =========================
void SceneManager::PrepareScene()
{
    m_basicMeshes->LoadPlaneMesh();
    m_basicMeshes->LoadBoxMesh();

    // REQUIRED TEXTURES
    CreateGLTexture("textures/grass.jpg", "grass");
    CreateGLTexture("textures/brick.jpg", "brick");
    CreateGLTexture("textures/metal.jpg", "metal");

    BindGLTextures();

    SetupLights();

    // Default material values for Phong lighting
    m_pShaderManager->setVec3Value(
        "material.diffuseColor",
        glm::vec3(1.0f, 1.0f, 1.0f));

    m_pShaderManager->setVec3Value(
        "material.specularColor",
        glm::vec3(1.0f, 1.0f, 1.0f));

    m_pShaderManager->setFloatValue(
        "material.shininess",
        32.0f);

    // Enable Phong lighting calculations
    m_pShaderManager->setIntValue(
        g_UseLightingName,
        true);

    

    // Main point light above the scene
    m_pShaderManager->setVec3Value(
        "pointLights[0].position",
        glm::vec3(0.0f, 8.0f, 2.0f));

    m_pShaderManager->setVec3Value(
        "pointLights[0].ambient",
        glm::vec3(0.25f, 0.20f, 0.15f));

    m_pShaderManager->setVec3Value(
        "pointLights[0].diffuse",
        glm::vec3(1.0f, 0.85f, 0.65f));

    m_pShaderManager->setVec3Value(
        "pointLights[0].specular",
        glm::vec3(1.0f, 1.0f, 1.0f));

    m_pShaderManager->setIntValue(
        "pointLights[0].bActive",
        true);

    // Secondary directional fill light
    m_pShaderManager->setVec3Value(
        "directionalLight.direction",
        glm::vec3(-0.5f, -1.0f, -0.5f));

    m_pShaderManager->setVec3Value(
        "directionalLight.ambient",
        glm::vec3(0.15f, 0.15f, 0.2f));

    m_pShaderManager->setVec3Value(
        "directionalLight.diffuse",
        glm::vec3(0.35f, 0.35f, 0.45f));

    m_pShaderManager->setVec3Value(
        "directionalLight.specular",
        glm::vec3(0.5f, 0.5f, 0.5f));

    m_pShaderManager->setIntValue(
        "directionalLight.bActive",
        true);

    OBJECT_MATERIAL grassMaterial;

    grassMaterial.diffuseColor =
        glm::vec3(1.0f, 1.0f, 1.0f);

    grassMaterial.specularColor =
        glm::vec3(0.8f, 0.8f, 0.8f);

    grassMaterial.shininess = 64.0f;

    grassMaterial.tag = "grass";

    m_objectMaterials.push_back(grassMaterial);
}

// =========================
// SCENE RENDER
// =========================
void SceneManager::RenderScene()
{
    glm::vec3 scaleXYZ;
    glm::vec3 positionXYZ;

    float rx = 0.0f, ry = 0.0f, rz = 0.0f;

    // =====================================================
    // OBJECT 1: GROUND (Grass Plane)
    // =====================================================
    scaleXYZ = glm::vec3(25.0f, 1.0f, 25.0f);
    positionXYZ = glm::vec3(0.0f, -1.0f, 0.0f);

    SetTransformations(scaleXYZ, rx, ry, rz, positionXYZ);
    SetShaderTexture("grass");
    SetTextureUVScale(12.0f, 12.0f);

    m_basicMeshes->DrawPlaneMesh();

    // =====================================================
    // OBJECT 2: HEDGE WALL (Brick Boxes Row)
    // =====================================================
    SetShaderTexture("brick");
    SetTextureUVScale(1.0f, 1.0f);

    // Left hedge
    scaleXYZ = glm::vec3(2.0f, 2.0f, 1.0f);
    positionXYZ = glm::vec3(-6.0f, 1.0f, 0.0f);
    SetTransformations(scaleXYZ, rx, ry, rz, positionXYZ);
    m_basicMeshes->DrawBoxMesh();

    // Right hedge
    scaleXYZ = glm::vec3(2.0f, 2.0f, 1.0f);
    positionXYZ = glm::vec3(6.0f, 1.0f, 0.0f);
    SetTransformations(scaleXYZ, rx, ry, rz, positionXYZ);
    m_basicMeshes->DrawBoxMesh();

    // =====================================================
    // OBJECT 3: CONE TOPIARY (Bushes)
    // =====================================================
    // reuse box as simplified cone-like bush substitute
    scaleXYZ = glm::vec3(1.5f, 3.0f, 1.5f);
    positionXYZ = glm::vec3(-2.0f, 1.5f, -3.0f);

    SetTransformations(scaleXYZ, rx, ry, rz, positionXYZ);
    SetShaderTexture("grass");
    m_basicMeshes->DrawBoxMesh();

    // second bush
    scaleXYZ = glm::vec3(1.5f, 2.5f, 1.5f);
    positionXYZ = glm::vec3(2.0f, 1.25f, -3.0f);

    SetTransformations(scaleXYZ, rx, ry, rz, positionXYZ);
    m_basicMeshes->DrawBoxMesh();

    // =====================================================
    // OBJECT 4: SPIRAL TOPIARY (MULTI-PART OBJECT)
    // =====================================================

    // base trunk (metal cylinder substitute = box since no cylinder mesh)
    scaleXYZ = glm::vec3(0.8f, 2.0f, 0.8f);
    positionXYZ = glm::vec3(0.0f, 1.0f, 2.0f);

    SetTransformations(scaleXYZ, rx, ry, rz, positionXYZ);
    SetShaderTexture("metal");
    m_basicMeshes->DrawBoxMesh();

    // mid layer
    scaleXYZ = glm::vec3(1.5f, 1.5f, 1.5f);
    positionXYZ = glm::vec3(0.0f, 3.0f, 2.0f);

    SetShaderTexture("grass");
    SetTransformations(scaleXYZ, rx, ry, rz, positionXYZ);
    m_basicMeshes->DrawBoxMesh();

    // top layer
    scaleXYZ = glm::vec3(1.0f, 1.0f, 1.0f);
    positionXYZ = glm::vec3(0.0f, 4.2f, 2.0f);

    SetTransformations(scaleXYZ, rx, ry, rz, positionXYZ);
    m_basicMeshes->DrawBoxMesh();
}