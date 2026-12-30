// TODO: maybe a step rate tho maybe after i do multiplayer
#pragma once
#include "../Entities/Entity/entity.hpp"
#include "../Entities/Player/player.hpp"
#include "collider.hpp"

class CollisionHandler
{
	public:
		void ResolvePlayer(Player& player, const std::vector<Entity*>& entities, float dt);
		void ResolveEntities(Entity& target, const std::vector<Entity*>& entities, XMFLOAT3& vel, bool& grounded,  float dt);
		RaycastHit Raycast(Ray& ray, const std::vector<Entity*>& entities);
		
		float GRAVITY_STR = 30.0f;

		CollisionInfo Info;
		// CollisionInfo CapHitInfo; idk maybe 
};

