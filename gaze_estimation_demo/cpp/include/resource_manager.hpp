#pragma once

#include "texture.hpp"
#include "shader.hpp"

#include <vector>
#include <memory>
#include <string>
#include <unordered_map>

namespace Resources {
	struct TextureInfo { std::string name; std::string path; };
	struct ShaderInfo { std::string name; std::string vPath; std::string fPath; };

	inline const std::vector<TextureInfo> AllTextures = {
		{ "Goods",       "images/Goods.png" },
		{ "SquareGoods", "images/SquareGoods.png" }
	};

	inline const std::vector<ShaderInfo> AllShaders = {
		{ "mesh_shader",   "shaders/mesh_shader.vert",   "shaders/mesh_shader.frag" },
		{ "simple_shader", "shaders/simple_shader.vert", "shaders/simple_shader.frag" },
		{ "gaze_shader",   "shaders/gaze.vert",          "shaders/gaze.frag" }
	};

	inline const std::string DEFAULT_WHITE = "White";
}

class ResourceManager
{
public:
	ResourceManager(const ResourceManager&) = delete;
	ResourceManager& operator=(const ResourceManager&) = delete;

	static void Init();
	static void Shutdown();

	static ResourceManager& GetInstance();
	std::shared_ptr<Shader> LoadShader(const std::string& name);
	std::shared_ptr<Shader> LoadShader(const std::string& name, const std::string& vPath, const std::string& fPath);
	std::shared_ptr<Texture2D> LoadTexture2D(const std::string& name);
	std::shared_ptr<Texture2D> LoadTexture2D(const std::string& name, const std::string& path);
private:
	ResourceManager();
	~ResourceManager();

	void InitDefaultTextures();
	void AutoLoad();
private:
	std::unordered_map<std::string, std::shared_ptr<Shader>> m_Shaders;
	std::unordered_map<std::string, std::shared_ptr<Texture2D>> m_Textures;
};