#include "CryingHead.hpp"
#include "../../Collider/CollisionHandler.hpp"
using namespace EB;

XMFLOAT3 YawToDir(float pyaw) {
	float yaw = XMConvertToRadians(pyaw);
	XMVECTOR dir = XMVectorSet(sinf(yaw), 0, cosf(yaw), 0.0f);
	
	XMFLOAT3 tar;
	XMStoreFloat3(&tar, dir);
	return tar;
}


void CryingHead::Instance::WaitUntilPlayerIsClose(Entity* e, Player& player, float dt) {
	XMVECTOR eyeposV = XMLoadFloat3(&player.GetChildCamera()->pos);
	XMVECTOR target = eyeposV - XMLoadFloat3(&e->transf.position);

	e->transf.rotation.z = 3.7f;
	float distanceToPlayer = XMVectorGetX(XMVector3Length(target));
	if (distanceToPlayer < this->DetectionRange) {
		this->State = CryingHeadState::CHASING;
		return;
	}

}

void CryingHead::Instance::UpdateState(Scene& scene, Player& player, float dt) {
	if (this->State == CryingHeadState::CHASING) 
	{
		LookAndChase(scene, EntityInstance, player, dt);
	}
	else if (this->State == CryingHeadState::IDLE) 
	{
		WaitUntilPlayerIsClose(EntityInstance, player, dt);
	}
	else if (this->State == CryingHeadState::CLIMBING) 
	{
		float dx = this->wallJumpPoint.x - EntityInstance->transf.position.x;
		float dz = this->wallJumpPoint.z - EntityInstance->transf.position.z;
		float horizontalDist = sqrtf(fabs(dx*dx + dz+dz));

		if (horizontalDist < 5.0f) {
			// this needs some sort of skin so it doesnt get stuck in the wall
			EntityInstance->transf.position = this->wallJumpPoint;

			this->State = CryingHeadState::COOLDOWN;
		}

	}
	else if (this->State == CryingHeadState::ATTACK)
	{
		if (!grounded) {}
		else {
			this->State = CryingHeadState::COOLDOWN;
		}
	}
	else if (this->State == CryingHeadState::COOLDOWN)
	{
		if (this->LungeInterval < SDL_GetTicks64() - this->lastLungeTime) canLunge = true;

		if (canLunge) this->State = CryingHeadState::IDLE;
		else { }
	}



}

void CryingHead::Instance::UpdateAnimState() {
	if (this->State == CryingHeadState::CHASING) 
	{
		EntityInstance->animator.SetAnimationSpeed(1.8f);
		EntityInstance->animator.PlayAnimation(*EntityInstance->GetModel(), 1);
	}
	else if (this->State == CryingHeadState::IDLE) 
	{
		EntityInstance->animator.SetAnimationSpeed(1);
		EntityInstance->animator.PlayAnimation(*EntityInstance->GetModel(), 0);
	}
	else if (this->State == CryingHeadState::CLIMBING)
	{
		EntityInstance->animator.SetAnimationSpeed(1);
		EntityInstance->animator.PlayAnimation(*EntityInstance->GetModel(), 0);
	}
	else if (this->State == CryingHeadState::ATTACK)
	{

	}
	else if (this->State == CryingHeadState::COOLDOWN)
	{
		EntityInstance->animator.SetAnimationSpeed(1);
		EntityInstance->animator.PlayAnimation(*EntityInstance->GetModel(), 0);
	}



}


void CryingHead::Instance::HandleCollision(Player& player) {
	Capsule cap; 
	cap.base   = this->EntityInstance->colliders[0].base;
	cap.tip    = this->EntityInstance->colliders[0].tip;
	cap.radius = this->EntityInstance->colliders[0].radius;

	if (CheckCapsuleIntersect(player.GetCollider(), cap)) { 
		if (SDL_GetTicks64() - this->attackDelay >= lastAttackTime) {
			player.DealDamage(1);
			this->lastAttackTime = SDL_GetTicks64();
			return;
		}
	}
}

XMFLOAT3 GetPerpendicular(XMFLOAT3& v) {
	XMFLOAT3 dirToPlayer = v;
	dirToPlayer.y = 0.0f; // flatten to horizontal plane

	XMVECTOR vDir = XMVector3Normalize(XMLoadFloat3(&dirToPlayer));
	XMVECTOR vUp = XMVectorSet(0, 1, 0, 0);

	XMVECTOR vRight = XMVector3Cross(vUp, vDir);
	

	XMFLOAT3 rightDir;
	XMStoreFloat3(&rightDir, vRight);
	return rightDir;
}

void CryingHead::Instance::ClimbNearestWall(Scene& scene, Player& player, float dt) { // kill me this is so bad
	XMVECTOR eyeposV = XMLoadFloat3(&player.GetChildCamera()->pos);
	XMVECTOR V_LineToPlayer = eyeposV - XMLoadFloat3(&this->EntityInstance->transf.position);
	XMVECTOR norm_LineToPlayer = XMVector3Normalize(V_LineToPlayer);
	//std::cout << grounded << '\n';
	XMFLOAT3 LineToPlayer;
	XMStoreFloat3(&LineToPlayer, norm_LineToPlayer);
	float distanceToPlayer = XMVectorGetX(XMVector3Length(V_LineToPlayer));

	XMFLOAT3 perpendecularLine = GetPerpendicular(LineToPlayer); 

	Ray rightPlayer;
	rightPlayer.origin = player.transf.position;
	rightPlayer.origin.y += 1;
	rightPlayer.dir = perpendecularLine;
	rightPlayer.maxLength = 5;
	RaycastHit rightRes = colhandler->Raycast(rightPlayer, scene.GetCollidableEntities());

	Ray leftPlayer;
	leftPlayer.origin = player.transf.position;
	leftPlayer.origin.y += 1;
	leftPlayer.dir = { -perpendecularLine.x, -perpendecularLine.y, -perpendecularLine.z };
	leftPlayer.maxLength = 5;
	RaycastHit leftRes = colhandler->Raycast(leftPlayer, scene.GetCollidableEntities());
	
	
	bool rightValid = rightRes.hit && rightRes.normal.y < 0.7f;
	bool leftValid = leftRes.hit && leftRes.normal.y < 0.7f;

	if (leftRes.hit || rightRes.hit) {
		RaycastHit wall = rightValid ? rightRes : leftRes;
		this->wallJumpPoint = wall.point;
		this->wallNormal = wall.normal;

		// jump to the wall instead of teleporting
		XMVECTOR wallpos = XMLoadFloat3(&wall.point);
		XMVECTOR V_LineToWall = wallpos - XMLoadFloat3(&EntityInstance->transf.position);
		XMVECTOR norm_LineToWall = XMVector3Normalize(V_LineToWall);

		XMFLOAT3 LineToWall;
		XMStoreFloat3(&LineToWall, norm_LineToWall);
		float dx = wall.point.x - EntityInstance->transf.position.x;
		float dz = wall.point.z - EntityInstance->transf.position.z;

		float horizontalDist = sqrtf(fabs(dx*dx + dz+dz));
		//std::cout << horizontalDist << '\n';
		float dirX = (horizontalDist < 1e-4f) ?  0.0f : (dx / horizontalDist);
		float dirZ = (horizontalDist < 1e-4f) ?  0.0f : (dz / horizontalDist);
		
		velocity.x = dirX * lungeSpeed;
		velocity.z = dirZ * lungeSpeed;
		velocity.y = jumpstr / horizontalDist;
		grounded = false;

	
		// flatten that bitch on the wall.. reminds me of a porno with the ssame name 
		// so you take the dir to the player and dot it with the wall normal thats how much is sticking out
		XMVECTOR bellyDir = -XMLoadFloat3(&wall.normal);
		XMVECTOR howMuchStickingOut = XMVector3Dot(V_LineToPlayer, -bellyDir);
		XMVECTOR face = V_LineToPlayer - -bellyDir * howMuchStickingOut;
		XMVECTOR norm_face = XMVector3Normalize(face);
		XMVECTOR thirdone = XMVector3Cross(bellyDir, norm_face); // i really dont know what to name this 
		
		XMMATRIX mat = XMMATRIX(
			norm_face, 
			bellyDir,
			thirdone,
			XMVectorSet(0,0,0,1)
		);
		XMVECTOR q = XMQuaternionRotationMatrix(mat);
		EntityInstance->transf.rotation = QuaternionToPitchYawRoll(q);

	

		this->State = CryingHeadState::CLIMBING;
	//	WallAttack(player, dt);
	}
}

void CryingHead::Instance::WallAttack(Player& player, float dt) {	
	XMVECTOR target = XMLoadFloat3(&player.GetChildCamera()->pos) - XMLoadFloat3(&this->EntityInstance->transf.position);
	XMVECTOR norm_target = XMVector3Normalize(target);
	//std::cout << grounded << '\n';
	XMFLOAT3 LineToPlayer;
	XMStoreFloat3(&LineToPlayer, norm_target);
	float distanceToPlayer = XMVectorGetX(XMVector3Length(target));
	
	float dx = player.GetChildCamera()->pos.x - EntityInstance->transf.position.x;
	float dz = player.GetChildCamera()->pos.z - EntityInstance->transf.position.z;
	float horizontalDist = sqrtf(dx*dx + dz+dz);

	float dirX = (horizontalDist < 1e-4f) ?  0.0f : (dx / horizontalDist);
	float dirZ = (horizontalDist < 1e-4f) ?  0.0f : (dz / horizontalDist);
	
	velocity.x = dirX * lungeSpeed;
	velocity.z = dirZ * lungeSpeed;
	velocity.y = jumpstr;
	grounded = false;

	this->State = CryingHeadState::ATTACK;
}		

void CryingHead::Instance::WallChase(Scene& scene, Player& player, float dt) {

	
}




void CryingHead::Instance::LookAndChase(Scene& scene, Entity* e, Player& player, float dt) {
	XMVECTOR eyeposV = XMLoadFloat3(&player.GetChildCamera()->pos);
	XMVECTOR target = eyeposV - XMLoadFloat3(&e->transf.position);
	XMVECTOR norm_target = XMVector3Normalize(target);
	//std::cout << grounded << '\n';
	XMFLOAT3 LineToPlayer;
	XMStoreFloat3(&LineToPlayer, norm_target);
	float distanceToPlayer = XMVectorGetX(XMVector3Length(target));


	if (distanceToPlayer > DetectionRange) {
		this->State = CryingHeadState::IDLE;
		return;
	}

	float yaw = atan2f(LineToPlayer.x, LineToPlayer.z) + (3.14f / 2);

	e->transf.rotation.y = yaw;
	e->transf.rotation.x = (3.14f / 2);
	e->transf.rotation.z = 3.7f;

	e->transf.position.x += LineToPlayer.x * 5.0f * dt;
	e->transf.position.z += LineToPlayer.z * 5.0f * dt;

	if (distanceToPlayer < 10.0f) {
		LungeAttack(player, dt);
		this->State = CryingHeadState::ATTACK;
	}
	
	// TODO
	if (distanceToPlayer < this->DetectionRange  &&  distanceToPlayer >= this->DetectionRange * .8f) {
		//this->ClimbAttack(player, dt);
		ClimbNearestWall(scene, player, dt);
	}
}

void CryingHead::Instance::LungeAttack(Player& player, float dt) {
	if (this->LungeInterval > SDL_GetTicks64() - this->lastLungeTime) {
		this->canLunge = false;
		this->State = CryingHeadState::COOLDOWN;
		return;
	}

	XMFLOAT3 eye = player.GetChildCamera()->pos;
	XMFLOAT3 pos = EntityInstance->transf.position;

	float dx = eye.x - pos.x;
	float dz = eye.z - pos.z;
	float horizDist = sqrtf(dx*dx + dz*dz);

	float dirX = (horizDist > 1e-4f) ? (dx / horizDist) : 0.0f;
	float dirZ = (horizDist > 1e-4f) ? (dz / horizDist) : 0.0f;

	velocity.x = dirX * lungeSpeed;
	velocity.z = dirZ * lungeSpeed;
	velocity.y = jumpstr;
	grounded = false;


	this->canLunge = true;
	this->lastLungeTime = SDL_GetTicks64();
}


void CryingHead::Instance::UpdateRays(Entity& e, Player& player, float yaw) {
	this->forwRay.origin = e.transf.position;
	this->forwRay.dir = YawToDir(yaw);
	this->forwRay.maxLength = 1;

	this->backRay.origin = e.transf.position;
	this->backRay.dir = YawToDir(yaw + 180.0f);
	this->backRay.maxLength = 1;
	

	this->rightRay.origin = e.transf.position;
	this->rightRay.dir = YawToDir(yaw + 90.0f);
	this->rightRay.maxLength = 1;
	

	this->leftRay.origin = e.transf.position;
	this->leftRay.dir	   = YawToDir(yaw - 90.0f);
	this->leftRay.maxLength = 1;

	this->upRay.origin = e.transf.position;
	this->upRay.dir = { 0,1,0 };
	this->upRay.maxLength = 1;
	
	this->bottomRay.origin = e.transf.position;
	this->bottomRay.dir = { 0, -1, 0 };
	this->bottomRay.maxLength = 1;
}

std::vector<CryingHead::Instance>& CryingHead::Manager::GetActiveInstances() { return this->ActiveInstances; }
std::vector<Entity*>  CryingHead::Manager::GetActiveEntityInstances() { return this->ActiveEntityInstances; }

CryingHead::Instance CryingHead::Manager::SpawnInstance(Core& core, Scene& scene, Player& player, CollisionHandler& handler, XMFLOAT3 pos ) {
	std::string id = "CryingHead_#0";
	if (!this->ActiveInstances.empty()) id = "CryingHead_#" + std::to_string(ActiveInstances.size());
	
	Instance cryingHead(handler);
	cryingHead.EntityInstance = scene.AddEntity(core, id, "Assets/3D/hostile/crying_head.glb", false, false);
	cryingHead.EntityInstance->transf.position = pos;
	cryingHead.EntityInstance->transf.scale = { 0.004f , 0.004f, 0.004f };
	cryingHead.EntityInstance->material.Roughness = 0.4f;
	cryingHead.EntityInstance->material.Metallic = 0.6f;
	cryingHead.EntityInstance->material.IBLStrength = 0.524f;
	cryingHead.EntityInstance->material.BaseColor.x = 0.978037f;
	cryingHead.EntityInstance->material.BaseColor.y = 1;
	cryingHead.EntityInstance->material.BaseColor.z = 0.554717f;

	XMFLOAT3 tip = { cryingHead.EntityInstance->transf.position.x, cryingHead.EntityInstance->transf.position.y + 1.0f , cryingHead.EntityInstance->transf.position.z };
	cryingHead.EntityInstance->AddCapsuleCollider("collider", cryingHead.EntityInstance->transf.position, tip, 1.0f, 0.6f);

	this->ActiveInstances.push_back(cryingHead);
	size_t currIdx = this->ActiveInstances.size() - 1;
	cryingHead.EntityInstance->script = [this, &player, &scene, currIdx](Entity* e, float dt)
	{
		Instance& inst = this->ActiveInstances[currIdx];

		Collider& cap = e->colliders[0];
		cap.base = e->transf.position;
		cap.tip = { e->transf.position.x, e->transf.position.y + cap.Height, e->transf.position.z };
		if (Freeze) return;

		inst.UpdateState(scene, player, dt);
		inst.UpdateAnimState();
		inst.HandleCollision(player);

		XMVECTOR norm_target = XMVector3Normalize(XMLoadFloat3(&player.GetChildCamera()->pos) - XMLoadFloat3(&e->transf.position));
		XMFLOAT3 LineToPlayer;
		XMStoreFloat3(&LineToPlayer, norm_target);
		float yaw = atan2f(LineToPlayer.x, LineToPlayer.z) + (3.14f / 2);
		inst.UpdateRays(*e, player, yaw);
	};

	this->ActiveEntityInstances.push_back(cryingHead.EntityInstance);

	return cryingHead;
}

// TODO: memory access violation 
void CryingHead::Manager::RemoveInstance(int id) {
	std::string strID = std::to_string(id);
	std::string targetID = "CryingHead_#" + strID;
	//for (const auto& inst : this->in)
	//std::erase_if(this->ActiveInstances, [&targetID](const Instance& I) { return I.EntityInstance->Name == targetID; });
	//std::erase_if(this->ActiveEntityInstances, [&targetID](const Entity* e) { return e->Name == targetID; });
	this->ActiveEntityInstances.shrink_to_fit();
	this->ActiveInstances.shrink_to_fit();
	return;
}
