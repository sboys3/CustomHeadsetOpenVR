#pragma once

namespace PoseStab {

struct Vec3 {
	double x = 0, y = 0, z = 0;
};

struct Quat {
	double x = 0, y = 0, z = 0, w = 1;
};

enum DeviceIndex : int {
	DeviceHmd = 0,
	DeviceLeftController = 1,
	DeviceRightController = 2,
	DeviceCount = 3,
};

struct ChannelParams {
	bool filter = true;
	double minCutoffHz = 1.5;
	double beta = 30.0;
	double derivativeCutoffHz = 3.0;
};

struct DeviceParams {
	bool enable = false;
	ChannelParams pos;
	ChannelParams rot;
	double intensity = 1.0;
	bool filterVelocity = true;
};

DeviceParams ControllerParamsForSensitivity(double sensitivity);

struct StabilizerParams {
	bool enable = false;
	DeviceParams device[DeviceCount];
};

struct Sample {
	double time = 0;
	Vec3 position;
	Quat rotation;
	Vec3 velocity;
	Vec3 angularVelocity;
	bool hasVelocity = true;
	bool positionValid = true;
	bool rotationValid = true;
};

struct Output {
	Vec3 position;
	Quat rotation;
	Vec3 velocity;
	Vec3 angularVelocity;
};

class PoseFilter {
public:
	PoseFilter();
	void Reset();
	void Process(const Sample& sample, const DeviceParams& params, Output& output);

private:
	bool positionInitialized = false;
	bool rotationInitialized = false;
	double lastTime = 0;
	Vec3 filteredPosition;
	Quat filteredRotation;
	Vec3 previousRawPosition;
	Quat previousRawRotation;
	Vec3 positionDerivative;
	Vec3 rotationDerivative;
	Vec3 filteredVelocity;
	Vec3 filteredAngularVelocity;
};

class PoseStabilizer {
public:
	void SetParams(const StabilizerParams& params);
	const StabilizerParams& GetParams() const { return params; }
	void ResetDevice(int device);
	void ResetAll();
	bool Update(int device, const Sample& sample, Output& output);

private:
	StabilizerParams params;
	PoseFilter filters[DeviceCount];
	bool prevEnabled[DeviceCount] = {};
};

double Dot(const Quat& a, const Quat& b);
double Length(const Vec3& value);
Quat Normalize(const Quat& value);
Quat Multiply(const Quat& a, const Quat& b);
Quat Conjugate(const Quat& value);
Quat Slerp(const Quat& a, Quat b, double amount);
double AngleBetween(const Quat& a, const Quat& b);
Quat FromAxisAngle(const Vec3& axis, double angle);

}  // namespace PoseStab