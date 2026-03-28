#include "resource_manager.hpp"

#include <iostream>
#include <assert.h>

static ResourceManager* s_Instance = nullptr;

ResourceManager::ResourceManager()
{
	std::cout << "Constructed ResourceManager." << std::endl;
}

ResourceManager::~ResourceManager()
{
	std::cout << "Destructed ResourceManager." << std::endl;
}

void ResourceManager::Init()
{
	assert(!s_Instance);
	s_Instance = new ResourceManager();
	s_Instance->AutoLoad();
	s_Instance->InitDefaultTextures();
}

void ResourceManager::Shutdown()
{
	delete s_Instance;
	s_Instance = nullptr;
}

ResourceManager& ResourceManager::GetInstance()
{
	assert(s_Instance);
	return *s_Instance;
}

std::shared_ptr<Shader> ResourceManager::LoadShader(const std::string& name)
{
	assert(m_Shaders.find(name) != m_Shaders.end());

	return m_Shaders[name];
}

std::shared_ptr<Shader> ResourceManager::LoadShader(const std::string& name, const std::string& vPath, const std::string& fPath)
{
	if (m_Shaders.find(name) != m_Shaders.end())
	{
		return m_Shaders[name];
	}
	std::shared_ptr<Shader> shader = std::make_shared<Shader>(vPath.c_str(), fPath.c_str());
	m_Shaders[name] = shader;
	
	return shader;
}

std::shared_ptr<Texture2D> ResourceManager::LoadTexture2D(const std::string& name)
{
	assert(m_Textures.find(name) != m_Textures.end());

	return m_Textures[name];
}

std::shared_ptr<Texture2D> ResourceManager::LoadTexture2D(const std::string& name, const std::string& path)
{
	if (m_Textures.find(name) != m_Textures.end())
	{
		return m_Textures[name];
	}

	std::shared_ptr<Texture2D> texture = Texture2D::LoadTextureFromFile(path.c_str());
	m_Textures[name] = texture;

	return texture;
}

void ResourceManager::InitDefaultTextures()
{
	std::shared_ptr<Texture2D> whiteTexture = Texture2D::Create(1, 1);
	uint32_t whiteTextureData = 0xffffffff;
	whiteTexture->SetData(&whiteTextureData, sizeof(uint32_t));

	m_Textures[Resources::DEFAULT_WHITE] = whiteTexture;
}

void ResourceManager::AutoLoad()
{
	using namespace Resources;
	for (const auto& texture : AllTextures)
	{
		LoadTexture2D(texture.name, texture.path);
	}
	for (const auto& shader : AllShaders)
	{
		LoadShader(shader.name, shader.vPath, shader.fPath);
	}
}
