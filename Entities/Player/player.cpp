#include "player.hpp"
#include "../../Collider/CollisionHandler.hpp"
#include "../../Renderer/Graphics/Scene/scene.hpp"
#include <thread>


Player::Player(Scene& pScene, float height) : Entity(), Height(height), scene(&pScene)
{
//	this->Update(handler, 0.0f);
}

//static float Yvel = 0.0f;
void Player::UpdateCapsule() {
	this->Collider.base = this->transf.position;
	this->Collider.tip = XMFLOAT3(
		this->transf.position.x,
		this->transf.position.y + this->Height,
		this->transf.position.z
	);
}

void Player::UpdateChildCam() {
	if (!this->childCam) return;

	this->childCam->pos.x = this->transf.position.x + 0.1f;
	this->childCam->pos.y = this->transf.position.y + (this->Height * 0.9f);
	this->childCam->pos.z = this->transf.position.z;

	XMFLOAT2 posOffset = this->HeadBob.GetPosOffset(); 
	XMFLOAT2 rotOffset = this->HeadBob.GetRotOffset(); 

	this->childCam->TranslateX(posOffset.x);
	this->childCam->TranslateY(posOffset.y);

	float basePitch = this->childCam->pitch;
	this->childCam->pitch += rotOffset.x;
	this->childCam->roll = rotOffset.y;

	this->childCam->UpdateViewMatrix();

	this->childCam->pitch = basePitch;
}

void Player::UpdateRays() {
	static XMFLOAT3 cpy = {0,0,0};
	if (this->childCam) cpy = this->childCam->up;

	// strip pitch from forward so its always relative to the body's dir
	XMVECTOR V_fwd = XMVectorSet(0, 0, 1, 0);
	if (this->childCam) V_fwd = XMLoadFloat3(&this->childCam->forward);
	XMVECTOR V_newFwd = XMVector3Normalize(XMVectorSet(XMVectorGetX(V_fwd), 0.0f, XMVectorGetZ(V_fwd), 0.0f));

	XMFLOAT3 horizontalDir;
	XMStoreFloat3(&horizontalDir, V_newFwd);

	this->ForwardRay.origin = XMFLOAT3(this->transf.position.x, this->transf.position.y + (this->Height * 0.5f), this->transf.position.z);
	this->ForwardRay.dir = horizontalDir;
	this->ForwardRay.maxLength = 1;

	this->CeilingRay.origin = XMFLOAT3(this->transf.position.x, this->transf.position.y + this->Height + 0.2f, this->transf.position.z);
	XMStoreFloat3(&this->CeilingRay.dir, V_newFwd); // when using this the forwardRay's dir works with the yaw
	//	however when i use the Yaw with the ceilingRay's dir both rays stay static .. wtf ?? 
	
	this->CeilingRay.dir = cpy;
	this->CeilingRay.maxLength = 1;

	this->CrouchDetRay.origin = XMFLOAT3(this->transf.position.x, this->transf.position.y + this->Height + 0.2f, this->transf.position.z);
	this->CrouchDetRay.dir = cpy;
	this->CrouchDetRay.maxLength = this->Height;

	this->UpperForwardRay.origin = XMFLOAT3(this->transf.position.x, this->transf.position.y + this->Height + 0.2f + CeilingRay.maxLength, this->transf.position.z);
	this->UpperForwardRay.dir = horizontalDir;
	this->UpperForwardRay.maxLength = 1;
}

void Player::UpdateHealth() {
	if (isDamaging) {
		// wait 1.5sec
		isDamagingStart = SDL_GetTicks64();
	}
	else {
		if (this->Health != 3) {
			float elapsedS = (SDL_GetTicks64() - isDamagingStart) / 1000.0f;

			if (elapsedS > 1.5f) {
				this->Health += 1;
				if (elapsedS > 3) {
					this->Health += 1;
					return;
				}
			}
		}
	}
}

void Player::Update(CollisionHandler& handler, float dt) {
	this->UpdateCapsule();
	this->arms->animator.Update(*arms->GetModel(), dt);
	this->UpdateHealth();
//	this->PositionViewModel(this->GetArms(), this->ArmsMat, childCam, dt);
		
	this->UpdatePlayerState(handler);
	this->UpdatePlayerAnimState();
	
	this->HeadBob.Update(dt);
	this->UpdateChildCam();
	this->UpdateRays();
}

void Player::UpdatePlayerState(CollisionHandler& handler) {
	static float gravity_cpy;
	if (State == PlayerState::NORMAL) {
		if (handler.GRAVITY_STR <= 0) handler.GRAVITY_STR = gravity_cpy;
		this->freezeArms = false;

		this->CheckLedge(handler);
	}
	else if (this->State == PlayerState::HangingOnLedge) {
		// disable movment and stuff
		this->AnimState = PlayerAnimationState::HANGING;
		this->freezeArms = true;

		static float _gravity_cpy = handler.GRAVITY_STR;
		this->velocity = XMFLOAT3(0, 0, 0);

		handler.GRAVITY_STR = 0;

		gravity_cpy = _gravity_cpy;
		
		SDL_PumpEvents();
		static Uint32 lastTimeChecked = 0;
		const Uint8* keys = SDL_GetKeyboardState(nullptr);
		static bool spaceIsDown = keys[SDL_SCANCODE_SPACE];
		Uint32 currentTime = SDL_GetTicks();
		if (currentTime - lastTimeChecked > 500) { 
			if (keys[SDL_SCANCODE_SPACE]) {// jump from Latching
				this->State = PlayerState::NORMAL;
				this->velocity.y = this->currentJumpPower * 1.2f;
				lastTimeChecked = currentTime;
			}
		}
	}

}

void Player::UpdatePlayerAnimState() {

	auto arms = this->arms->GetModel();
	if (this->AnimState == PlayerAnimationState::IDLE)
	{
		this->arms->animator.PlayAnimation(*arms, 2);

		this->HeadBob.SetParams(0.008f, 1.8f, 4.0f);
		this->HeadBob.BobWhile(true); 
	}
	else if (this->AnimState == PlayerAnimationState::WALKING && !this->isSliding)
	{
		this->arms->animator.PlayAnimation(*arms, 3);

		this->HeadBob.SetParams(0.03f, 8.0f, 6.0f);
		this->HeadBob.BobWhile(true);
	}
	else if (this->AnimState == PlayerAnimationState::RUNNING && this->grounded)
	{
		this->arms->animator.PlayAnimation(*arms, 0);

		this->HeadBob.SetParams(0.05f, 13.0f, 6.0f);
		this->HeadBob.BobWhile(true);

		float req_vel = XMVectorGetX(XMVector3Length(XMLoadFloat3(&this->velocity)));
		float vel = 0.0f;
		if (req_vel != 0) vel = (req_vel / 10.0f) * 0.7f;
		this->arms->animator.SetAnimationSpeed(1.0f + vel);
	}
	else if (this->AnimState == PlayerAnimationState::HANGING)
	{
		this->arms->animator.PlayAnimation(*arms, 1);
		this->HeadBob.BobWhile(false);
	}
	else if (this->AnimState == PlayerAnimationState::SLIDING)
	{
		this->arms->animator.PlayAnimation(*arms, 4);
		this->HeadBob.BobWhile(false);
	}
	else if (this->AnimState == PlayerAnimationState::AIRBORNE) // same as walking animation
	{
		this->arms->animator.PlayAnimation(*arms, 3);

		this->HeadBob.SetParams(0.05f, 13.0f, 6.0f);
		this->HeadBob.BobWhile(true);
	}
}

void Player::CheckLedge(CollisionHandler& handler) {
	RaycastHit ForwardRay_result = handler.Raycast(this->ForwardRay, scene->GetCollidableEntities());
	RaycastHit UpperForwardRay_result = handler.Raycast(this->UpperForwardRay, scene->GetCollidableEntities());
	RaycastHit CeilingRay_result = handler.Raycast(this->CeilingRay, scene->GetCollidableEntities());

	if (ForwardRay_result.hit && !CeilingRay_result.hit && !UpperForwardRay_result.hit) {
		LedgeRay.origin = ForwardRay_result.point;
		LedgeRay.dir = XMFLOAT3(0, -1, 0);
		LedgeRay.maxLength = this->Height * 0.25f;

		RaycastHit LedgeRay_result = handler.Raycast(LedgeRay, scene->GetCollidableEntities());
		if (LedgeRay_result.hit) {
			this->CanLatch = true;
		}
		else {
			this->CanLatch = false;
		}
	}
	else {
		this->CanLatch = false;
	}
}

void Player::PositionViewModel(Entity* viewModel, XMMATRIX& mat, Camera* cam, float dt) {
	mat = XMMatrixIdentity();
	mat *= viewModel->GetWorldMat();

	XMMATRIX pos = XMMatrixTranslationFromVector(XMLoadFloat3(&cam->pos));
	XMMATRIX rot;// = XMMatrixTranslationFromVector(XMLoadFloat3(&this->childCam->forward));
	
	if (this->AnimState == PlayerAnimationState::HANGING) {
		//float y = atan2f(this->ledgeNormal.x, this->ledgeNormal.z) + 3.14f;
		rot = XMMatrixRotationY(hangyaw);
	}
	else {
		rot = cam->GetRotationMatrix(false);
	}

	mat *= XMMatrixScaling(1.0f, 1.0f, 1.0f) * rot * pos;

	viewModel->GetModel()->Update(dt);
}

// fov changing is rough, when you like press shift+space+w while being idle the camera snaps kinda idk why
// i think changing the fov based on velocity is better
void Player::HandleInput(CollisionHandler& handler, float dt, int movespeed, SDL_Event& event, const Uint8* KeyScan, XMVECTOR camForward, XMVECTOR camRight) {
	if (this->State == PlayerState::NORMAL) {
	

		XMVECTOR forward = XMVector3Normalize(XMVectorSet(XMVectorGetX(camForward), 0.0f, XMVectorGetZ(camForward), 0.0f));
		XMVECTOR right = XMVector3Normalize(XMVectorSet(XMVectorGetX(camRight), 0.0f, XMVectorGetZ(camRight), 0.0f));
		XMVECTOR movDir = XMVectorSet(0, 0, 0, 0);

		Uint64 current = SDL_GetTicks64();
		if (!KeyScan[SDL_SCANCODE_W] && !KeyScan[SDL_SCANCODE_A] && !KeyScan[SDL_SCANCODE_S] && !KeyScan[SDL_SCANCODE_D]) {
			this->AnimState = PlayerAnimationState::IDLE;
			this->isSprinting = false;
		}

		static float SprintelapsedStart = 0;
		static float SprintelapsedEnd = 0;
		if ((KeyScan[SDL_SCANCODE_W])) {
			movDir += forward;
			
			if (!isSliding && KeyScan[SDL_SCANCODE_LSHIFT]) {
				SprintelapsedStart += dt;

				float t = SprintelapsedStart / 0.4f;
				float newfov = std::clamp(std::lerp(80.0f, 90.0f, t), 80.0f, 90.0f);

			//	this->childCam->SetFov(newfov);
				this->AnimState = PlayerAnimationState::RUNNING;
				float req_vel = XMVectorGetX(XMVector3Length(XMLoadFloat3(&this->velocity)));
				bool canSlide = req_vel < 12.5f ? false : true; //14

				this->isSprinting = true;
				this->isCrouched = false;
				bool coolDownPassed = (current - this->lastSlideTime) > 700; // 700ms
				if (grounded && canSlide && coolDownPassed && KeyScan[SDL_SCANCODE_C]) {
					this->isSliding = true;
				}
				else {
					//  this->isSliding = false;
				}
				SprintelapsedEnd = 0;
			}
			else {
				this->AnimState = PlayerAnimationState::WALKING;
				this->isSprinting = false;
				SprintelapsedEnd += dt;
				float t = SprintelapsedEnd / 0.4f;
				float newfov = std::clamp(std::lerp(90.0f, 80.0f, t), 80.0f, 90.0f);

			//	this->childCam->SetFov(newfov);
				SprintelapsedStart = 0;
			}
		}
		else {
			// t should be 0.0 if fov is 90, t should be 1 if fov is 80
			SprintelapsedEnd += dt;

			float currentFov = childCam->GetFov();
			float t = SprintelapsedEnd / 0.4f; 
			float targetFov = std::lerp(90.0f, 80.0f, t);
			targetFov = std::clamp(targetFov, 80.0f, 90.0f);

			float blend = 1.0f - std::exp(-10.0f); // might wanna mul by dt 
			float newfov = std::lerp(currentFov, targetFov, blend);

			//this->childCam->SetFov(newfov);
			
			SprintelapsedStart = 0;

			this->isSprinting = false;
		}

		if ((KeyScan[SDL_SCANCODE_S] ||
			KeyScan[SDL_SCANCODE_D] ||
			KeyScan[SDL_SCANCODE_A]) &&
			!KeyScan[SDL_SCANCODE_LSHIFT]) this->AnimState = PlayerAnimationState::WALKING;


		static float cpy = this->groundAccel;
		if (this->isSprinting && !this->isSliding) {
			float newAcc = cpy * 2.28;
			this->groundAccel = newAcc;
		}
		else {
			this->groundAccel = cpy;
		}
		
		static float elapsedStart = 0;
		static float elapsedEnd = 0;
		if (KeyScan[SDL_SCANCODE_LCTRL] && !this->isSliding && !this->isSprinting) {
			elapsedStart += dt;

			static float newSpd = cpy * 0.5f;
			this->isCrouched = true;
			float t = elapsedStart / 0.1f; // sec??
			this->Height = std::lerp(2.5f, 1.0f, t);
			this->Height = std::clamp(this->Height, 1.0f, 2.5f);

			this->groundAccel = newSpd;

			RaycastHit result = handler.Raycast(this->CeilingRay, scene->GetCollidableEntities());

			if (!result.hit) {
				this->CanStand = true;
			}
			else {
				this->CanStand = false;
			}

			elapsedEnd = 0;
		}
		else {
			if (this->CanStand) {
				this->isCrouched = false;
				elapsedEnd += dt;
				
				float t = elapsedEnd / 0.1f;
				this->Height = std::lerp(1.0f, 2.5f, t);
				this->Height = std::clamp(this->Height, 1.0f, 2.5f);
				
				//elapsedEnd = 0;
				elapsedStart = 0;
			}
			else {

			}
		}
		

		bool SlidePressedThisFrame = this->isSliding && !this->SlideWasDown;
		this->SlideWasDown = this->isSliding;
		if (SlidePressedThisFrame) this->slideStartTime = current;

		static float GrndDragcpy = this->groundDrag;
		if (this->isSliding) {
			this->AnimState = PlayerAnimationState::SLIDING;
			this->isSprinting = false;
			float SlidingTime = (float)(current - this->slideStartTime); // in ms
			float norm_progress = SlidingTime / this->MAX_SLIDE_DURATION;
			if (norm_progress > 1.0f) norm_progress = 1.0f;

			float speedMultiplier = 1.0f - norm_progress;

			if (speedMultiplier < 0.5f && KeyScan[SDL_SCANCODE_LSHIFT]) {
				this->lastSlideTime = current;
				this->isSliding = false;
			}

			//if (norm_progress >= 1.0f) {
			//	this->lastSlideTime = current;
			//	this->isSliding = false;
			//}

			float maxSlideAccel = cpy * 5.0f;
			this->groundAccel = maxSlideAccel * speedMultiplier;

			this->groundDrag = GrndDragcpy + (5.0f * norm_progress); // smoother stop

			float newHeight = 1.0f;
			this->Height = newHeight;
		}
		else {
			this->groundDrag = GrndDragcpy;
		}

		if (KeyScan[SDL_SCANCODE_S]) movDir -= forward;
		if (KeyScan[SDL_SCANCODE_D]) movDir += right;
		if (KeyScan[SDL_SCANCODE_A]) movDir -= right;

		//if (KeyScan[SDL_SCANCODE_LCTRL]) this->transf.position.y -= movespeed * dt;
		if (KeyScan[SDL_SCANCODE_M]) this->transf.position.y += movespeed * dt;


		static float zoomstart = 0;
		static float zoomend   = 0;
		float zoomspeed = 0.2f;
		if (KeyScan[SDL_SCANCODE_Z]) {
			zoomstart += dt;
			float t = zoomstart / zoomspeed;
			float newFov = std::lerp(88.0f, 40.0f, t);
			newFov = std::clamp(newFov, 40.0f, 88.0f);
			childCam->SetFov(newFov);
			zoomend = 0;
		}
		else {
			zoomend += dt;
			float t = zoomend / zoomspeed;
			float newFov = std::lerp(childCam->GetFov(), 88.0f, t);
			newFov = std::clamp(newFov, 40.0f, 88.0f);
			childCam->SetFov(newFov);
			zoomstart = 0;
		}

		// if (KeyScan[SDL_SCANCODE_LCTRL]) this->transf.position.y -= movespeed * dt;
		XMVECTOR vel = XMLoadFloat3(&this->velocity);
		XMVECTOR horizontalVel = XMVectorSet(XMVectorGetX(vel), 0.0f, XMVectorGetZ(vel), 0.0f);

		float currentAccel = this->grounded ? this->groundAccel : this->airAccel;
		float currentDrag = this->grounded ? this->groundDrag : this->airDrag;

		// accelerate or deaccelerate
		if (XMVectorGetX(XMVector3LengthSq(movDir)) > 0.0f) {
			movDir = XMVector3Normalize(movDir);
			horizontalVel += movDir * currentAccel * dt;

			// clamp top speed without destroying velocity direction
			float speed = movespeed * XMVectorGetX(XMVector3Length(horizontalVel));

			if (speed > MAX_SPEED) {
				horizontalVel = (horizontalVel / speed) * MAX_SPEED;

			}

		}else {
			// if no keys are pressing apply drag
			float speed = movespeed * XMVectorGetX(XMVector3Length(horizontalVel));

			if (speed > 0.0f) {
				float drop = speed * currentDrag * dt;
				float newSpeed = std::max(0.0f, speed - drop);
				horizontalVel = (horizontalVel / speed) * newSpeed;
			}
		}

		vel = XMVectorSet(XMVectorGetX(horizontalVel), XMVectorGetY(vel), XMVectorGetZ(horizontalVel), 0.0f);


		bool spaceIsDown = KeyScan[SDL_SCANCODE_SPACE];

		// this should be !spaceWasDown however this makes it very unresponsive, for now this works
		bool spacePressedThisFrame = spaceIsDown && this->spaceWasDown;
		this->spaceWasDown = spaceIsDown;
		if (spacePressedThisFrame && this->grounded) {
			this->isSliding = false;
			this->AnimState = PlayerAnimationState::AIRBORNE;

			Uint64 current = SDL_GetTicks64();
			Uint64 FatigueTime = 700;// 1000
			this->currentJumpPower = jumpPower;

			if (current - this->lastJumpTime < FatigueTime) {
				float fatigueRecovery = (float)(current - this->lastJumpTime) / FatigueTime; // normalized from 0 to 1

				this->currentJumpPower = this->jumpPower * fatigueRecovery;
			}

			vel = XMVectorSetY(vel, this->currentJumpPower);
			grounded = false;

			lastJumpTime = current;
		}

		if (current - lastHangTime >= 1000) { // 1s interval
			if (this->CanLatch && KeyScan[SDL_SCANCODE_E]) {
				this->hangyaw = this->childCam->yaw;
				this->State = PlayerState::HangingOnLedge;
				this->lastHangTime = current;
			}
		}


		XMStoreFloat3(&this->velocity, vel);

/*
		float unorm_vel = XMVectorGetX(XMVector3Length(horizontalVel));
		float norm_vel = std::clamp(unorm_vel / 14.0f, 0.0f, 1.0f);
		//std::cout << norm_vel << '\n';
		

		float newfov = std::lerp(80.0f,90.0f, norm_vel);
		newfov = std::clamp(newfov, 80.0f, 90.0f);
		this->childCam->SetFov(newfov);
*/


	}

	if (this->State == PlayerState::HangingOnLedge) {
		if (KeyScan[SDL_SCANCODE_S]) {
			this->State = PlayerState::NORMAL;
		}
	}
}


void Player::AddArmsViewModel(std::unique_ptr<Entity>& model) {
    if (model) {
        this->arms = model.get(); 
    }
}

void Player::AddChildCamera(Camera& camera) {
	this->childCam = &camera;

	this->childCam->pos.x = this->transf.position.x; 
	this->childCam->pos.y = this->transf.position.y + (this->Height * 0.9f);
	this->childCam->pos.z = this->transf.position.z;
}

void Player::RemoveChildCamera() {
	if (childCam == nullptr) {
		MessageBoxA(NULL, "No Child Camera Attached.\nCalling RemoveChildCamera() too many times!", "Player::RemoveChildCamera() Failed!", MB_OK | MB_ICONERROR);
		return;
	}
	else {
		this->childCam = nullptr;
	}
}


Player::~Player() {

}