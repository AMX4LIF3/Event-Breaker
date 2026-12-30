#include "Parser.hpp"


void tokenize(std::string key, std::string value, Dummy& dummy, std::string & path) {
	if (key.empty() || value.empty()) {
		std::cout << "WARNING EMPTY KEY OR VALUE\n";
		return;
	}

	if (key == "ID ") dummy.name = value;
	else if (key == "Path ") path = value;
	else if (key == "TranslationX ") dummy.transf.position.x = std::stof(value);
	else if (key == "TranslationY ") dummy.transf.position.y = std::stof(value);
	else if (key == "TranslationZ ") dummy.transf.position.z = std::stof(value);
	else if (key == "RotationX ")	 dummy.transf.rotation.x = std::stof(value);
	else if (key == "RotationY ")	 dummy.transf.rotation.y = std::stof(value);
	else if (key == "RotationZ ")	 dummy.transf.rotation.z = std::stof(value);
	else if (key == "ScaleX ")		 dummy.transf.scale.x = std::stof(value);
	else if (key == "ScaleY ")		 dummy.transf.scale.y = std::stof(value);
	else if (key == "ScaleZ ")		 dummy.transf.scale.z = std::stof(value);
	else if (key == "BakeModelTransformations ") dummy.baketransf = std::stoi(value);
	else if (key == "Roughness ") dummy.material.roughness = std::stof(value);
	else if (key == "Metallic ") dummy.material.metallic = std::stof(value);
	else if (key == "AO ") dummy.material.ao = std::stof(value);
	else if (key == "BaseColor_R ") dummy.material.TintColor.x = std::stof(value);
	else if (key == "BaseColor_G ") dummy.material.TintColor.y = std::stof(value);
	else if (key == "BaseColor_B ") dummy.material.TintColor.z = std::stof(value);
	else if (key == "BaseColor_W ") dummy.material.TintColor.w = std::stof(value);
	else if (key == "Push ") {
		if (value == " TriangleMesh" || value == "TriangleMesh") {
			dummy.AddMeshCollider();
			dummy.collidable = true;
		}

		else if (value == " Box" || value == "Box") {
			/// TODO
			dummy.collidable = true;
		}

		else {
			std::cout << "couldnt assign collder..\n";
		}
	}
	else {
		std::cout << "No KeyWord Defined As [" + key + "] found..\n";
	}
}

void EntityParser::LoadScene(Core & core, Scene & scene, std::string filePath) {
	std::ifstream source(filePath);
	//  std::string path = " ";
		//std::string assignOP = ":";
	std::string currentKey = "";
	std::string currentValue = "";
	bool buildingKey = true;
	bool buildingValue = false;
	Dummy dummy;
	bool inEntity;
	std::string line;
	while (std::getline(source, line)) {
		// strip these annoying shits because fuckiing windows wooo
		//if (line.empty() && line.back() == '/r') line.pop_back();
		if (!line.empty() && line.back() == '\r') line.pop_back();

		if (line == "0x67") {
			dummy = Dummy(); // clear it 
			inEntity = true;
			continue;
		}
		if (line == "0x69") {
			if (inEntity) {
				this->target.push_back(dummy); // save it 
				inEntity = false;
			}
			continue;
		}

		size_t colonPos = line.find(":"); // because : acts as the assign operator we have to detect it 
		if (colonPos == std::string::npos) continue; // not valid -> skip
		
		// now with operator pos we know exactly where the colon is
		// finding the colon means that theres a key to the left and its value is right 
		// relative to the colon, we know the starting and ending position using the \n symbol
		currentKey = line.substr(0, colonPos);
		currentValue = line.substr(colonPos + 1);

		//std::cout << currentKey << " : " << currentValue << '\n';
		// clean it up from empty spaces
		if (!currentValue.empty() && currentValue.front() == ' ') currentValue.erase(0, 1);

		tokenize(currentKey, currentValue, dummy, dummy.path);
	}

	//  this->target.push_back(dummy);

	for (const auto& d : this->target) {

		//this->AddEntity(core, e.Name, path, );

		bool isCollidable = d.colliders.empty() ? false : true;

		if (scene.modelCache.find(d.path) == scene.modelCache.end()) {
			// if not loaded put it in the shader ptr
			scene.modelCache[d.path] = std::make_shared<Model>(core, d.path, !isCollidable, d.baketransf);
		}

		//auto tar = std::find(entities.begin(), entities.end(), name);
		
		/*
		for (const auto& e : scene.GetEntities()) {
			if (e.get()->Name == d.name) {
				MessageBoxA(NULL, "Entity with matching name already exists..", "Scene::AddEntity() Failed!", MB_OK | MB_ICONERROR);
				return nullptr;
			}
		}
		*/

		auto entity = std::make_unique<Entity>(d.name, scene.modelCache[d.path], !isCollidable);

		if (!entity.get()->GetModel()->IsValid()) {
			scene.modelCache.erase(d.path);
			return;
		}

		// position
		entity->transf = d.transf;

		// colliders
		entity->colliders = d.colliders; // faulty


		// Now you might think, what drives a man so crazy he becomes THAT paranoid

		// well you see when you spend an hour debugging only for the problem to be that you misstyped "=" as "=="

		// you'll start to see things more clearly

		/*
		for (const auto& c : entity->colliders) {
			if (c.Type == CollisionType::TriangleMesh) {
				std::cout << entity->Name << " Has MeshCollider\n"; // doesn't print
			}
			else if (c.Type == CollisionType::Box) {
				std::cout << entity->Name << " Has a box Collider\n"; // doesn't print
			}
			else if (c.Type == CollisionType::Capsule) {
				std::cout << entity->Name << " Has a Capsule Collider (its not implemented as of 29-10-26 but whatever)\n"; // doesn't print
			}
			else {
				std::cout << entity->Name << " Has something else???\n";
			}
		}
        */

		//entity->


		// materials
		entity->material.Roughness = d.material.roughness;
		entity->material.Metallic = d.material.metallic;
		entity->material.IBLStrength = d.material.ao;
		entity->material.BaseColor = d.material.TintColor;

		// misc
		entity->MulByRootNodeTransf = d.baketransf;
		//  Entity* entity_ptr = entity.get();
		scene.entities.push_back(std::move(entity));

		//  return entity_ptr;

	}

	//return target;

}

