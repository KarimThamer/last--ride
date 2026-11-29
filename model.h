// =====================================================================
//  DMET502 - Project 2
//  model.h : loads a 3D model file with Assimp (learnopengl.com/Model-Loading/Model)
//  Parses the file, walks the node tree, turns every aiMesh into our
//  own Mesh, and caches textures so one image is never loaded twice.
//  Usage (Lab 4):   Model ourModel("models/backpack/backpack.obj");
//                   ourModel.Draw(ourShader);
// =====================================================================
#ifndef MODEL_H
#define MODEL_H

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <stb_image.h>   // STB_IMAGE_IMPLEMENTATION is defined in main.cpp

#include <string>
#include <vector>
#include <iostream>
#include <fstream>

#include "mesh.h"
#include "shader.h"

unsigned int TextureFromFile(const char* path, const std::string& directory);

class Model
{
public:
    std::vector<Texture> textures_loaded;   // cache: every texture loaded so far
    std::vector<Mesh>    meshes;
    std::string          directory;

    // bakeParts = true: some files keep each part's position in the file's node
    // tree (which this loader otherwise ignores) -> bake it into the vertices
    Model(const std::string& path, bool bakeParts = false)
    {
        loadModel(path, bakeParts);
    }

    void Draw(const Shader& shader) const
    {
        for (unsigned int i = 0; i < meshes.size(); i++)
            meshes[i].Draw(shader);
    }

private:
    void loadModel(const std::string& path, bool bakeParts)
    {
        Assimp::Importer importer;
        unsigned int flags = aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_CalcTangentSpace;
        if (bakeParts)
        {
            flags |= aiProcess_PreTransformVertices;
            importer.SetPropertyBool(AI_CONFIG_PP_PTV_KEEP_HIERARCHY, true);   // keep the parts separate
        }
        const aiScene* scene = importer.ReadFile(path, flags);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            std::cout << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
            return;
        }
        // texture paths in the file are relative to the model's folder
        directory = path.substr(0, path.find_last_of("/\\"));
        processNode(scene->mRootNode, scene);
        // print the size of the model (before scaling) to help choose its scale
        glm::vec3 lo(1e9f), hi(-1e9f);
        for (const Mesh& m : meshes)
            for (const Vertex& v : m.vertices) { lo = glm::min(lo, v.Position); hi = glm::max(hi, v.Position); }
        glm::vec3 size = hi - lo;
        std::cout << "Loaded " << path << " (" << meshes.size() << " meshes, "
                  << textures_loaded.size() << " textures) size " << size.x << " x " << size.y << " x " << size.z
                  << ", min corner (" << lo.x << ", " << lo.y << ", " << lo.z << ")" << std::endl;
    }

    // visit every node, then its children (a model is a tree of meshes)
    void processNode(aiNode* node, const aiScene* scene)
    {
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++)
            processNode(node->mChildren[i], scene);
    }

    // convert Assimp's data into our Vertex / index / Texture lists
    Mesh processMesh(aiMesh* mesh, const aiScene* scene)
    {
        std::vector<Vertex>       vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture>      textures;

        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            vertex.Position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
            if (mesh->HasNormals())
                vertex.Normal = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
            else
                vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
            if (mesh->mTextureCoords[0])   // only the first set of texture coordinates
                vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            else
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);
            vertices.push_back(vertex);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
        std::vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
        textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
        std::vector<Texture> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
        textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

        return Mesh(vertices, indices, textures);
    }

    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, const std::string& typeName)
    {
        std::vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
        {
            aiString str;
            mat->GetTexture(type, i, &str);
            bool skip = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++)
            {
                if (textures_loaded[j].path == str.C_Str())
                {
                    textures.push_back(textures_loaded[j]);   // already loaded
                    skip = true;
                    break;
                }
            }
            if (!skip)
            {
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), directory);
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture);
            }
        }
        return textures;
    }
};

// many downloaded models store texture paths from the artist's own PC
// (e.g. "C:\Users\artist\Desktop\wood.jpg"). If the stored path does not exist,
// keep only the file name and look next to the model and in a "textures" folder.
inline std::string findTextureFile(const std::string& path, const std::string& directory)
{
    std::string name = path.substr(path.find_last_of("/\\") + 1);
    std::string candidates[] = {
        directory + '/' + path,
        directory + '/' + name,
        directory + "/textures/" + name,
        directory + "/../textures/" + name,
    };
    for (const std::string& c : candidates)
    {
        std::ifstream f(c);
        if (f.good()) return c;
    }
    return directory + '/' + path;   // not found: the error message shows this path
}

// load an image file into an OpenGL texture (Lab 5 "T": stbi_load -> glTexImage2D)
inline unsigned int TextureFromFile(const char* path, const std::string& directory)
{
    std::string filename = findTextureFile(std::string(path), directory);

    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
    if (data && nrComponents == 2)
    {
        // grey + alpha images (2 bytes per pixel) have no matching format below:
        // reload them as RGBA (4 bytes per pixel), otherwise OpenGL reads past the end of the data
        stbi_image_free(data);
        data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 4);
        nrComponents = 4;
    }
    if (data)
    {
        GLenum format = GL_RGB;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);   // safe for any image width
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    else
    {
        std::cout << "Texture failed to load at path: " << filename << std::endl;
    }
    stbi_image_free(data);
    return textureID;
}
#endif
