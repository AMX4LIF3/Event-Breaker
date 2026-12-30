#pragma once
#include <DirectXMath.h>
using namespace DirectX;

class Bobbing
{
public:
	void BobFor(float duration); // in ms
	void BobWhile(bool target);
	void SetParams(float Amp, float freq, float blendSpd) { 
		this->tarAmp = Amp;
		this->tarFreq = freq;
		this->tarBlendSpd = blendSpd;
	}
	
	void Update(float dt);

	XMFLOAT2 GetPosOffset(); // xy
	XMFLOAT2 GetRotOffset(); // pitch and yaw

	float Amplitude = 0.05f;
//	float Duration;
	//float Delay;
	float Frequency = 13.0f;
	float Counter = 0.0f;
	float BlendSpeed = 6.0f;
	bool isBobbing = false;

private:

	float tarAmp = 0.05f;
	float tarFreq = 13.0f;
	float tarBlendSpd = 6.5f;

	float weight = 0.0f; // from 0-1
	float phase = 0.0f;
};

