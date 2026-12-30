#pragma once
#include <DirectXMath.h>
#include <string>

using namespace DirectX;

enum class CollisionType{Box, TriangleMesh, Capsule};

struct Capsule {
	XMFLOAT3 base; // (world space)
	XMFLOAT3 tip;  // freaky.. (also world space)
	float radius = 0.4f;
	Capsule() : base(0, 0, 0), tip(0, 1, 0), radius(0.5f) {}; // default constructor so this shit doesnt scream at me

	Capsule(XMFLOAT3 B, XMFLOAT3 T, float R)
		: base(B), tip(T), radius(R) { /* (. Y. ) delicioso */ }
};

inline XMFLOAT3 QuaternionToPitchYawRoll(XMVECTOR q)
{
	XMMATRIX m = XMMatrixRotationQuaternion(q);
	XMFLOAT4X4 f;
	XMStoreFloat4x4(&f, m);

	float pitch = asinf(-f._32);
	float yaw, roll;

	if (fabsf(cosf(pitch)) > 1e-4f)
	{
		yaw = atan2f(f._31, f._33);
		roll = atan2f(f._12, f._22);
	}
	else
	{
		yaw = atan2f(-f._13, f._11);
		roll = 0.0f;
	}

	return XMFLOAT3(pitch, yaw, roll);
}


// check Real Time Collision Detection ch.5
inline float ClosestPtSegmentSegment(XMFLOAT3 p1, XMFLOAT3 q1, XMFLOAT3 p2, XMFLOAT3 q2, float& s, float& t, XMFLOAT3& c1, XMFLOAT3& c2) {
	XMVECTOR vP1 = XMLoadFloat3(&p1);
	XMVECTOR vP2 = XMLoadFloat3(&p2);
	XMVECTOR vQ1 = XMLoadFloat3(&q1);
	XMVECTOR vQ2 = XMLoadFloat3(&q2);

	XMVECTOR d1 = vQ1 - vP1; // dir of segment 1
	XMVECTOR d2 = vQ2 - vP2; // dir of segment 2
	XMVECTOR r =  vP1 - vP2;

	XMVECTOR a = XMVector3Dot(d1, d1); // Squared length of segment S1, always nonnegative
	XMVECTOR e = XMVector3Dot(d2, d2); // Squared length of segment S2, always nonnegative
	XMVECTOR f = XMVector3Dot(d2, r);
	float epsilon = 1e-4f;


	// check if either or both segments degenerate into points
	if (XMVectorGetX(a) <= epsilon && XMVectorGetX(e) <= epsilon) {
		// Both segments degenerate into points
		s = t = 0.0f;
		c1 = p1;
		c2 = p2;
		return XMVectorGetX((XMVector3Dot(XMLoadFloat3(&c1) - XMLoadFloat3(&c2), XMLoadFloat3(&c1) - XMLoadFloat3(&c2))));
	}
	if (XMVectorGetX(a) <= epsilon) {
		// first segment degenerates into a point
		s = 0.0f;
		t = XMVectorGetX(XMVectorDivide(f, e)); // s = 0 => t = (b*s + f) / e = f / e
		t = std::clamp(t, 0.0f, 1.0f);
	}
	else {
		float c = XMVectorGetX(XMVector3Dot(d1, r));
		if (XMVectorGetX(e) <= epsilon) {
			// Second segment degenerates into a point
			t = 0.0f;
			
			s = std::clamp(-c / XMVectorGetX(a), 0.0f, 1.0f); // t = 0 => s = (b*t - c) / a = -c / a
		}
		else {
			// The general nondegenerate case starts here
			float b =  XMVectorGetX(XMVector3Dot(d1, d2));
			float denom = XMVectorGetX(a) * XMVectorGetX(e) - b * b; // Always nonnegative
			// If segments not parallel, compute closest point on L1 to L2 and
			// clamp to segment S1. Else pick arbitrary s (here 0)
			if (denom != 0.0f) {
				s = std::clamp( (b * XMVectorGetX(f) - c * XMVectorGetX(e)) / denom, 0.0f, 1.0f);
			}
			else s = 0.0f;

			float tnom = b * s + XMVectorGetX(f);
			if (tnom < 0.0f) {
				t = 0.0f;
				s = std::clamp(-c / XMVectorGetX(a), 0.0f, 1.0f);
			}
			else if (tnom > XMVectorGetX(e)) {
				t = 1.0f;
				s = std::clamp((b - c) / XMVectorGetX(a), 0.0f, 1.0f);
			}
			else {
				t = tnom / XMVectorGetX(e);
			}
		}
	}
	XMVECTOR vc1 = vP1 + d1 * s;
	XMStoreFloat3(&c1, vc1);

	XMVECTOR vc2 = vP2 + d2 * t;
	XMStoreFloat3(&c2, vc2);

	return XMVectorGetX(XMVector3LengthSq(vc1 - vc2));
}

inline bool CheckCapsuleIntersect(Capsule& A, Capsule& B) {
	float s, t;
	XMFLOAT3 c1, c2;
	float distance = ClosestPtSegmentSegment(A.base, A.tip, B.base, B.tip, s, t, c1, c2);

	float SumRadii = A.radius + B.radius;
	if (distance <= SumRadii * SumRadii) return true;
	else return false;
}

typedef struct BVHNode {
	XMFLOAT3 Min, Max;

	int left, right;
	int index; 
	int count;

	bool isLeaf = false;
};

typedef struct Collider { 
	std::string Id; 
	CollisionType Type; 
	
	// only fill those if you're using Box collider
	XMFLOAT3 Min = { 0,0,0 };
	XMFLOAT3 Max = { 1,1,1 };
	XMFLOAT3 Offset = { 0,0,0 };
	
	// only fill these if you're using Capsule collider
	XMFLOAT3 base; // world space
	XMFLOAT3 tip;  // also world space
	//XMFLOAT3 CapOffset;
	float radius = 0.4f;
	float Height = 1.0f;
	void Capsule(XMFLOAT3 B, XMFLOAT3 T, float h, float R = 0.4f)
	{ 
		this->Height = h;
		this->radius = R;
		this->base = B;
		this->tip = T;
	}

	bool NoPush = false;   // disables collision response, useful if you want to make triggers note that Raycasting will still work 
	bool Suppress = false; // fully disables collision detection  
	bool WorldReactive = false; // this will make the collider interact with the other colliders, set to false if you want only the player to collide with it 
};

typedef struct CollisionInfo {
	XMVECTOR Normal = XMVectorZero();
	float Depth = 0.0f;
	bool Hit = false;
	XMVECTOR point = XMVectorZero();
	std::string Id = "N/A";
};

typedef struct CollisionResult {
	float groundDepth = 0.0f;
	float wallDepth = 0.0f;
	XMVECTOR groundNormal = XMVectorZero();
	XMVECTOR wallNormal = XMVectorZero();
	XMVECTOR groundWorldNormal = XMVectorZero(); 
	XMVECTOR wallWorldNormal = XMVectorZero();   
	bool hitGround = false;
	bool hitWall = false;
};
