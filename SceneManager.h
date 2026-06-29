#pragma once

#include <string>
#include <vector>
#include <GL/glew.h>
#include <glm/glm.hpp>

class ShaderManager;
class ShapeMeshes;

// IMPORTANT: this must match your framework definition
struct OBJECT_MATERIAL
{
    glm::vec3 diffuseColor;
    glm::vec3 specularColor;
    float shininess;
    std::string tag;
};

struct TextureTag
{
    GLuint ID;
    std::string tag;
};

class SceneManager
{
public:
    SceneManager(ShaderManager* pShaderManager);
    ~SceneManager();

    bool CreateGLTexture(const char* filename, std::string tag);

    void BindGLTextures();
    void DestroyGLTextures();

    void PrepareScene();
    void RenderScene();

    int FindTextureID(std::string tag);
    int FindTextureSlot(std::string tag);

    bool FindMaterial(std::string tag, OBJECT_MATERIAL& material);

    void SetTransformations(glm::vec3 scaleXYZ,
        float XrotationDegrees,
        float YrotationDegrees,
        float ZrotationDegrees,
        glm::vec3 positionXYZ);

    void SetShaderColor(float r, float g, float b, float a);
    void SetShaderTexture(std::string textureTag);
    void SetTextureUVScale(float u, float v);
    void SetShaderMaterial(std::string materialTag);

    void SetupLights();

private:
    ShaderManager* m_pShaderManager;
    ShapeMeshes* m_basicMeshes;

    std::vector<TextureTag> m_textureIDs;
    std::vector<OBJECT_MATERIAL> m_objectMaterials;

    int m_loadedTextures = 0;
};