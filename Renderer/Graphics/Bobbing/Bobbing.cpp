#include "Bobbing.hpp"
#include <cmath>

void Bobbing::BobFor(float duration) { // in ms


} 

void Bobbing::BobWhile(bool target) {
	this->isBobbing = target;
}

void Bobbing::Update(float dt) {
	this->Amplitude = std::lerp(this->Amplitude, this->tarAmp, this->tarBlendSpd * dt);
	this->Frequency = std::lerp(this->Frequency, this->tarFreq, this->tarBlendSpd * dt);

	float targetWeight = isBobbing ? 1.0f : 0.0f;
	this->weight = std::lerp(this->weight, targetWeight, this->BlendSpeed * dt);
	
	// annoying decay 
	if (this->weight < 0.001f) {
		this->weight = 0.0f;
		this->Counter = 0.0f; 
	}
	else {
		this->Counter += dt * this->Frequency;
	}
}


XMFLOAT2 Bobbing::GetPosOffset() { // figure 8 headbob, kinda like how indians bob their head when they speak
	float x = sin(this->Counter) * this->Amplitude * this->weight;
	float y = -std::abs(std::sin(this->Counter * 2)) * this->Amplitude * this->weight;

	return XMFLOAT2(x, y);

}
XMFLOAT2 Bobbing::GetRotOffset() {
	float pitch = std::sin(2 * this->Counter) * (this->Amplitude * 0.5f) * weight; 
	float roll = cos(this->Counter) * (this->Amplitude * 0.5f) * weight; 

	return XMFLOAT2(pitch, roll);
}