#pragma once
#include "../CameraBase.h"

class FPSCamera : public CameraBase
{
public:
	FPSCamera()							= default;
	~FPSCamera()			override	= default;

	void Init()				override;
	void PostUpdate()		override;
};