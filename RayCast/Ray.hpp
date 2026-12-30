#pragma once

#include <d3d11.h>
#include <DirectXMath.h>

using namespace DirectX;

struct RaycastHit { // pretty sure thats how unity does it no?
	bool hit = false;
	float length = 0.0f;
	XMFLOAT3 point = {0,0,0}; // world space 
	XMFLOAT3 normal; 
	
	// could add flags here but ahhh
};

class Ray 
{
public: 
	float length; 
	XMFLOAT3 origin = {0,0,0};
	XMFLOAT3 dir = {0,0,1};
	float maxLength = 10;

	XMVECTOR At(float dist) const {
		// this will point along the ray at distance dist
		XMVECTOR origVec = XMLoadFloat3(&origin);
		XMVECTOR dirVec = XMLoadFloat3(&dir);
		return XMVectorMultiplyAdd(dirVec, XMVectorReplicate(dist), origVec);
	}

};


