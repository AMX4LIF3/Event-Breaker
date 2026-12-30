#pragma once
#include "../../Resources/ModelHandle.hpp"
#include "../../Collider/collider.hpp"
#include <functional> 

class Core;
class Scene;
class Shader;
class Model;

using namespace DirectX; 

typedef struct Transform { 
	XMFLOAT3 position = { 0,0,0 };
	XMFLOAT3 rotation = { 0,0,0 };
	XMFLOAT3 scale	  =	{ 1,1,1 };
};

typedef struct alignas(16) MaterialBuffer 
{
	DirectX::XMFLOAT4 BaseColor;    
	float Metallic;                 
	float Roughness;                
	float IBLStrength;         
	float Emissive;
};


class Entity {
	public:

		Entity(const std::string& name, std::shared_ptr<Model> model, bool IsCollidable);
		Entity();

		virtual ~Entity();


		void Update(float dt); 
		std::function<void(Entity*, float)> script; // this allows for a lambda style script, the float is there for delta time or whatever shit you want
													// looks cool af aswell									 
												   /// TODO: id say a context struct would be much better to pass for the script similar to the UI 
	

		void AddMeshCollider();
		void AddBoxCollider(std::string name, XMFLOAT3 min, XMFLOAT3 max, XMFLOAT3 offset = {0,0,0});
		void AddCapsuleCollider(std::string name, XMFLOAT3 B, XMFLOAT3 T, float h, float R = 0.4f,  bool NoPush = false);

		void RemoveMeshCollider();

		Collider* FindColliderByName(std::string id);
		void 	 RemoveColliderByName(std::string id);
	//	void	 RemoveCollider(Collider& col);


		XMMATRIX GetWorldMat() const;
		

		Model* GetModel(); 
		void SetName(const std::string& namestr);

		Transform transf;
		XMMATRIX worldMat = XMMatrixIdentity();
		std::string Name = "UnNamed"; // ID 
		MaterialBuffer material;
		std::vector<Collider> colliders;
		bool MulByRootNodeTransf = false;

		Animator animator;


	
	private:
		std::shared_ptr<Model> model = nullptr; 
		bool Collidable = false; 
};


