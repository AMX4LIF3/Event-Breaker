#pragma once

class Shake
{
	void ShakeFor(float duration); // in ms
	void ShakeWhile(bool target);

	void Update(); 

	float Amplitude;
	float Duration;
	float Delay;
	float Frequency;
	float Counter;
	float isShaking = false;

private: 
	float weight = 0.0f;
};

