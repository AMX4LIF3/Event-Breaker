#pragma once
#include "../../Renderer/Graphics/Scene/scene.hpp"

namespace EB {
	namespace CryingHead {

		enum class CryingHeadState {
			IDLE,
			CHASING,
			CLIMBING,
			ATTACK,
			COOLDOWN
		};

		inline bool Freeze = false;


		class Instance {
		public:
			Instance(CollisionHandler& handler) {
				this->colhandler = &handler;
			}

			void UpdateState(Scene& scene, Player& player, float dt);
			void UpdateAnimState();
			void HandleCollision(Player& player);
			void UpdateRays(Entity& e, Player& player, float yaw);

			Entity* EntityInstance = nullptr;

			float DetectionRange = 30.0f;
			float lungeSpeed = 30.0f;
			float jumpstr = 16.0f;
			float LungeInterval = 1500.0f;
			float WallAttackInterval = 1500.0f;

			bool grounded = false;
			XMFLOAT3 velocity;
			CryingHeadState State = CryingHeadState::IDLE;
			Ray forwRay;
			Ray backRay;
			Ray rightRay;
			Ray leftRay;
			Ray bottomRay;
			Ray upRay;

			bool canLunge = true;
			//bool canAttack = true;
			float attackDelay = 1500; 
		private:
			XMFLOAT3 wallJumpPoint;
			XMFLOAT3 wallNormal;

			Uint64 lastLungeTime = 0;
			Uint64 lastAttackTime = 0;
			void WaitUntilPlayerIsClose(Entity* e, Player& player, float dt);
			void LungeAttack(Player& player, float dt);

			void LookAndChase(Scene& scene, Entity* e, Player& player, float dt);
			void ClimbNearestWall(Scene& scene, Player& player, float dt);
			void WallChase(Scene& scene, Player& player, float dt);
			void WallAttack(Player& player, float dt);
			CollisionHandler* colhandler;
		};

		class Manager {
		public:

			Instance SpawnInstance(Core& core, Scene& scene, Player& player, CollisionHandler& handler, XMFLOAT3 pos = { 0,0,0 });
			void RemoveInstance(int id);
			std::vector<Instance>& GetActiveInstances();
			std::vector<Entity*>  GetActiveEntityInstances();

		private:
			std::vector<Instance> ActiveInstances;
			std::vector<Entity*>  ActiveEntityInstances;

		};


	};


};
