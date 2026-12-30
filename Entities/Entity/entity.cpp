#include "entity.hpp"
#include <algorithm>

Entity::Entity() : Collidable(false), model(nullptr), Name("un-named") {}

Entity::Entity(const std::string& name, std::shared_ptr<Model> model, bool IsCollidable) 
	: model(model), Name(name)
{
	// best example of premature optimization now why not remove it? cuz its really tangled with the code rn so im too lazy
	this->model.get()->ClearData = !this->Collidable; 

	material.BaseColor = DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f); 
	material.Metallic = 0.0f;           
	material.Roughness = 0.5f;          
	material.IBLStrength = 1.0f;   
	material.Emissive = 0.0f;

	// for some reason models with bones get rotated weirdly hence this
	// also HasBones has weird behaviour so HasAnimations() is fine for now
	if (model.get()->HasAnimations()) transf.rotation.x = 1.57f; 
}
Entity::~Entity() {}

void Entity::AddMeshCollider() {
	if (!this->colliders.empty()) {
		for (const auto& c : this->colliders) {
			if (c.Type == CollisionType::TriangleMesh) {
				std::string msg = "The specified Entity [" + this->Name + "] already has a MeshCollider\n";
				SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, "AddMeshCollider() Warning!", msg.c_str(), nullptr);
				return;
			}
		}
	}
	
	Collider col;
	col.Type = CollisionType::TriangleMesh;
	col.Id = "MeshCollider";
	this->colliders.push_back(col);
}

void Entity::RemoveMeshCollider() {
	if (!this->colliders.empty()) {
		for (const auto& c : this->colliders) {
			if (c.Type == CollisionType::TriangleMesh) {
				this->RemoveColliderByName(c.Id);
				return;
			}
		}
	}
	else {
		std::string msg = "The specified Entity [" + this->Name + "] Does Not contain any Collider Components!.\n";
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Entity::RemoveMeshCollider() Failed!", msg.c_str(),  nullptr);
		return;
	}
	
	std::string msg = "The specified Entity [" + this->Name + "] Does Not contain a MeshCollider Component.\n";
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Entity::RemoveMeshCollider() Failed!", msg.c_str(),  nullptr);
	return;
}

void Entity::AddBoxCollider(std::string name, XMFLOAT3 min, XMFLOAT3 max, XMFLOAT3 offset) {
	for (const auto& c : this->colliders) {
		if (c.Id == name) {
			std::string msg = "The specified Entity [" + this->Name + "] Already has a collider named [" + name + "].\n";
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Entity::AddBoxCollider() Failed!", msg.c_str(),  nullptr);
			return;
		}
	}

	Collider col;
	col.Id  = name;
	col.Max = max;
	col.Min = min;
	col.Offset = offset;
	col.Type = CollisionType::Box;
	this->colliders.push_back(col);
}

void Entity::AddCapsuleCollider(std::string name, XMFLOAT3 B, XMFLOAT3 T, float h, float R, bool NoPush) {
	for (const auto& c : this->colliders) {
		if (c.Id == name) {
			std::string msg = "The specified Entity [" + this->Name + "] Already has a collider named [" + name + "].\n";
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Entity::AddCapsuleCollider() Failed!", msg.c_str(),  nullptr);
			return;
		}
	}

	Collider col; 
	col.Id = name;
	col.Type = CollisionType::Capsule;
	col.Capsule(B, T, h, R);
	col.NoPush = NoPush;
	this->colliders.push_back(col);
}


Collider* Entity::FindColliderByName(std::string id) {
	for (auto& col : this->colliders) {
		if (col.Id == id) {
			return &col;
		}
	}

	std::string msg = "The specified Entity [" + this->Name + "] Does Not contain a collider named [" + id + "].\n";
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Entity::FindColliderByName() Failed!", msg.c_str(),  nullptr);
	
	// desperate ik
	static Collider dummy;
	dummy.Type = CollisionType::Box;
	dummy.Max = XMFLOAT3(1, 1, 1);
	dummy.Min = XMFLOAT3(0, 0, 0);
	return &dummy;
}

//void Entity::RemoveCollider(Collider& col) {
	
//}

void Entity::RemoveColliderByName(std::string id) {
	auto it = std::erase_if(this->colliders, [&id](Collider col) 
	{
		return col.Id == id;
	});

	if (it == 0) {
		std::string msg = "The Specified Entity [" + this->Name + "] Does Not contain a collider named [" + id + "].";
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Entity::RemoveColliderByName() Failed!", msg.c_str(), nullptr);
		return;
	}


}

void Entity::Update(float dt) {
	this->animator.Update(*this->GetModel(), dt);

	if (this->Collidable) {
		// do zum stuff

	}
	else {
		// also do zum stuff

	}
	
	if (script) script(this, dt);
}

void Entity::SetName(const std::string& namestr) {
	this->Name = namestr;
}

// eventually this would get dirty but thats IF i load a shit ton of stuff like 10k entities..for now it works.
XMMATRIX Entity::GetWorldMat() const {
	XMVECTOR vPos   = XMLoadFloat3(&this->transf.position);
	XMVECTOR vRot   = XMLoadFloat3(&this->transf.rotation);
	XMVECTOR vScale = XMLoadFloat3(&this->transf.scale);

	// now we convert em to matrixes
	XMMATRIX mTranslate = XMMatrixTranslationFromVector(vPos); 
	XMMATRIX mScale		= XMMatrixScalingFromVector(vScale);
	XMMATRIX mRot		= XMMatrixRotationRollPitchYawFromVector(vRot);

	// SRT
	return mScale * mRot * mTranslate;
}

Model* Entity::GetModel() {
	return this->model.get();
}





