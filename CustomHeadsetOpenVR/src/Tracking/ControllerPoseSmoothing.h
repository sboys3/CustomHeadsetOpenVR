#pragma once

#include "PoseStabilizer.h"
#include <openvr_driver.h>
#include <cstdint>

namespace PoseStab {

struct ControllerPoseSmoothingConfigSnapshot {
	bool enabled = false;
	double sensitivity = 0.0;
	uint32_t generation = 0;
};

inline int ControllerSmoothingDeviceForRole(vr::ETrackedControllerRole role) {
	if (role == vr::TrackedControllerRole_LeftHand) return DeviceLeftController;
	if (role == vr::TrackedControllerRole_RightHand) return DeviceRightController;
	return -1;
}

inline bool RefreshControllerPoseSmoothingConfig(
	PoseStabilizer& stabilizer,
	bool enabled,
	double sensitivity,
	uint32_t generation,
	uint32_t& appliedGeneration) {
	if (generation == appliedGeneration) return false;

	StabilizerParams params;
	params.enable = enabled;
	const DeviceParams controllerParams = ControllerParamsForSensitivity(sensitivity);
	params.device[DeviceLeftController] = controllerParams;
	params.device[DeviceRightController] = controllerParams;
	stabilizer.SetParams(params);
	appliedGeneration = generation;
	return true;
}

template <typename ReadCurrentConfig>
inline bool RefreshControllerPoseSmoothingConfigIfChanged(
	PoseStabilizer& stabilizer,
	uint32_t observedGeneration,
	uint32_t& appliedGeneration,
	ReadCurrentConfig&& readCurrentConfig) {
	if (observedGeneration == appliedGeneration) return false;

	const ControllerPoseSmoothingConfigSnapshot config = readCurrentConfig();
	return RefreshControllerPoseSmoothingConfig(
		stabilizer,
		config.enabled,
		config.sensitivity,
		config.generation,
		appliedGeneration);
}

inline bool ApplyControllerPoseSmoothing(PoseStabilizer& stabilizer, int device, double sampleTime, vr::DriverPose_t& pose) {
	if (device != DeviceLeftController && device != DeviceRightController) return false;

	const bool orientationValid = pose.poseIsValid &&
		(pose.result == vr::TrackingResult_Running_OK || pose.result == vr::TrackingResult_Fallback_RotationOnly);
	const bool positionValid = orientationValid && pose.result == vr::TrackingResult_Running_OK;
	Sample sample;
	sample.time = sampleTime;
	sample.positionValid = positionValid;
	sample.rotationValid = orientationValid;
	if (positionValid) {
		sample.position = {pose.vecPosition[0], pose.vecPosition[1], pose.vecPosition[2]};
		sample.velocity = {pose.vecVelocity[0], pose.vecVelocity[1], pose.vecVelocity[2]};
	}
	if (orientationValid) {
		sample.rotation = {pose.qRotation.x, pose.qRotation.y, pose.qRotation.z, pose.qRotation.w};
		sample.angularVelocity = {pose.vecAngularVelocity[0], pose.vecAngularVelocity[1], pose.vecAngularVelocity[2]};
	}

	Output output;
	if (!stabilizer.Update(device, sample, output)) return false;
	if (positionValid) {
		pose.vecPosition[0] = output.position.x;
		pose.vecPosition[1] = output.position.y;
		pose.vecPosition[2] = output.position.z;
		pose.vecVelocity[0] = output.velocity.x;
		pose.vecVelocity[1] = output.velocity.y;
		pose.vecVelocity[2] = output.velocity.z;
	}
	if (orientationValid) {
		pose.qRotation.x = output.rotation.x;
		pose.qRotation.y = output.rotation.y;
		pose.qRotation.z = output.rotation.z;
		pose.qRotation.w = output.rotation.w;
		pose.vecAngularVelocity[0] = output.angularVelocity.x;
		pose.vecAngularVelocity[1] = output.angularVelocity.y;
		pose.vecAngularVelocity[2] = output.angularVelocity.z;
	}
	return true;
}

}  // namespace PoseStab