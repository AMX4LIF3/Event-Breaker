#pragma once
#include "../../Renderer/Graphics/Scene/scene.hpp"

struct Material { float roughness, ao, metallic; XMFLOAT4 TintColor; };

class Dummy {
public:
	Dummy() {

	}
	~Dummy() {

	}

	std::string name;
	std::string path;
	Transform transf;
	Material material;
	std::vector<Collider> colliders;
	bool collidable = false;
	bool baketransf = false;

	void AddMeshCollider() {
		Collider col;
		col.Type = CollisionType::TriangleMesh;
		col.Id = "Mesh_Collider";
		colliders.push_back(col);
	};
};

class EntityParser
{
public: 
	void LoadScene(Core& core, Scene& scene, std::string filePath);

private:
	std::vector<Dummy> target;
};

