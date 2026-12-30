#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "../Entity/entity.hpp"
#include "../../RayCast/Ray.hpp"
#include "../../Renderer/Graphics/Bobbing/Bobbing.hpp"
#include <SDL2/SDL.h>

class CollisionHandler;

enum class PlayerState {
	NORMAL,
	HangingOnLedge
};

enum class PlayerAnimationState {
	IDLE,
	RUNNING,
	WALKING,
	AIRBORNE, 
	SLIDING, 
	HANGING
};


class Player : public Entity {

public:

//	Player() : Height(1.0f) {};
	Player(Scene& pScene, float height);

	~Player();

	void Update(CollisionHandler& handler, float dt);
	void UpdateCapsule(); // you dont need to call this just leave it, not unless yk what you're doing
	void UpdatePlayerAnimState();
	void UpdatePlayerState(CollisionHandler& handler);
	void UpdateRays();
	void UpdateHealth();

	void HandleInput(CollisionHandler& handler, float dt, int movespeed, SDL_Event& event, const Uint8* KeyScan, XMVECTOR camForward, XMVECTOR camRight);
	void PositionViewModel(Entity* viewModel, XMMATRIX& mat, Camera* cam, float dt);

	void AddChildCamera(Camera& camera);
	void RemoveChildCamera();
	void AddArmsViewModel(std::unique_ptr<Entity>& model);

	Capsule& GetCollider() { return this->Collider; };

	void DealDamage(int val) {
		this->Health -= val;
		this->isDamaging = true;
		return;
	}
	

	PlayerState State = PlayerState::NORMAL;
	PlayerAnimationState AnimState = PlayerAnimationState::IDLE;

	float Height = 1.0f;
	XMFLOAT3 velocity = XMFLOAT3(0.0f, 0.0f, 0.0f);
	bool grounded = false;
	bool isMoving = false; // TODO implement with the physics enigne
	bool CanMove = true;
	bool CanLatch = false;
	bool isCrouched = false;
	bool isSliding = false;
	bool isSprinting = false;
	bool CanStand = true;
	bool Dead = false;

	float groundAccel = 70.0f;
	float airAccel = 15.0f;
	float groundDrag = 12.0f;
	float airDrag = 1.0f;
	
	int Health = 3;
	bool isDamaging = false;


	float jumpPower = 14.0f;
	float slidePower = 1.0f;
	bool spaceWasDown = false;
	float currentJumpPower = 0.0f;
	Uint64 lastJumpTime = 0;
	
	bool   SlideWasDown = false;
	Uint64 lastSlideTime = 0;
	Uint64 slideStartTime = 0;

	bool   HangWasDown = false;
	Uint64 lastHangTime = 0;
	Uint64 HangStartTime = 0;


	bool freezeArms = false;

	float MAX_SPEED = 20000.0f; //20000
	float MAX_SLIDE_DURATION = 1500.0f; // 1.5 sec

	Entity* GetArms() {
		if (this->arms) {
			return arms;
		}
		else {
			std::cout << "Yeah this is bad..\n";
		}
	}

	Ray ForwardRay;
	Ray CeilingRay;
	Ray LedgeRay;
	Ray CrouchDetRay;
	Ray UpperForwardRay;

	Camera* GetChildCamera() const {
		if (childCam) {
			return this->childCam;
		}
		else {
			// FUCK
			//std::cout << "Player::GetChildCamera() fuck :/ \n";

			static Camera dummy(8.0f, 13.0f, -20.0f);
			return &dummy;
			
		}
	}

	Bobbing HeadBob;
	XMMATRIX ArmsMat;

private:
	Uint64 isDamagingStart = 0;
	void UpdateChildCam();
	void CheckLedge(CollisionHandler& handler);
	float hangyaw = 0.0f;

	Entity* arms = nullptr;
	Scene* scene;
	Capsule Collider;
	Camera* childCam;
	XMFLOAT3 ledgeNormal;
	//CollisionHandler* collisionhandler;
};
