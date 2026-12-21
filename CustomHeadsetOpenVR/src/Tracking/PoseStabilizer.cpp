#include "PoseStabilizer.h"

#include <algorithm>
#include <cmath>

namespace PoseStab {

static constexpr double kPi = 3.14159265358979323846;
static constexpr double kMaxGapSec = 0.5;

static inline Vec3 Add(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline Vec3 Sub(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline Vec3 Mul(const Vec3& value, double scale) { return {value.x * scale, value.y * scale, value.z * scale}; }
static inline double Clamp(double value, double lower, double upper) { return value < lower ? lower : (value > upper ? upper : value); }
static inline bool Finite(double value) { return std::isfinite(value); }
static inline bool Finite(const Vec3& value) { return Finite(value.x) && Finite(value.y) && Finite(value.z); }
static inline bool Finite(const Quat& value) { return Finite(value.x) && Finite(value.y) && Finite(value.z) && Finite(value.w); }

double Length(const Vec3& value) { return std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z); }
double Dot(const Quat& a, const Quat& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }

Quat Normalize(const Quat& value) {
	const double norm = std::sqrt(Dot(value, value));
	if (!(norm > 1e-12) || !Finite(norm)) return Quat{0, 0, 0, 1};
	return {value.x / norm, value.y / norm, value.z / norm, value.w / norm};
}

Quat Multiply(const Quat& a, const Quat& b) {
	return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
		a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
		a.w * b.z + a.z * b.w + a.x * b.y - a.y * b.x,
		a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

Quat Conjugate(const Quat& value) { return {-value.x, -value.y, -value.z, value.w}; }

static inline Quat Negate(const Quat& value) { return {-value.x, -value.y, -value.z, -value.w}; }

static Vec3 ToRotationVector(Quat value) {
	if (value.w < 0) value = Negate(value);
	const double vectorLength = std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
	if (vectorLength < 1e-12) return {2.0 * value.x, 2.0 * value.y, 2.0 * value.z};
	const double scale = 2.0 * std::atan2(vectorLength, value.w) / vectorLength;
	return {value.x * scale, value.y * scale, value.z * scale};
}

double AngleBetween(const Quat& a, const Quat& b) { return 2.0 * std::acos(Clamp(std::fabs(Dot(a, b)), 0.0, 1.0)); }

Quat Slerp(const Quat& a, Quat b, double amount) {
	double dot = Dot(a, b);
	if (dot < 0) {
		b = Negate(b);
		dot = -dot;
	}
	if (dot > 0.9995) return Normalize({a.x + (b.x - a.x) * amount, a.y + (b.y - a.y) * amount, a.z + (b.z - a.z) * amount, a.w + (b.w - a.w) * amount});
	const double theta = std::acos(Clamp(dot, -1.0, 1.0));
	const double sinTheta = std::sin(theta);
	const double weightA = std::sin((1.0 - amount) * theta) / sinTheta;
	const double weightB = std::sin(amount * theta) / sinTheta;
	return Normalize({a.x * weightA + b.x * weightB, a.y * weightA + b.y * weightB, a.z * weightA + b.z * weightB, a.w * weightA + b.w * weightB});
}

Quat FromAxisAngle(const Vec3& axis, double angle) {
	const double axisLength = Length(axis);
	if (axisLength < 1e-12) return Quat{0, 0, 0, 1};
	const double scale = std::sin(angle * 0.5) / axisLength;
	return {axis.x * scale, axis.y * scale, axis.z * scale, std::cos(angle * 0.5)};
}

static inline double Alpha(double cutoffHz, double dt) {
	const double tau = 1.0 / (2.0 * kPi * std::max(cutoffHz, 1e-6));
	return dt / (dt + tau);
}

static inline double EffectiveMinCutoff(const ChannelParams& channel, const DeviceParams& device) {
	return channel.minCutoffHz / std::max(0.05, device.intensity);
}

DeviceParams ControllerParamsForSensitivity(double sensitivity) {
	DeviceParams params;
	params.enable = true;
	const double value = Finite(sensitivity) ? (sensitivity < 0.0 ? 0.0 : (sensitivity > 100.0 ? 100.0 : sensitivity)) : 0.0;
	const bool lowerHalf = value <= 50.0;
	const double t = lowerHalf ? value / 50.0 : (value - 50.0) / 50.0;
	const auto interpolate = [t](double start, double end) { return start + (end - start) * t; };
	params.pos.filter = params.rot.filter = true;
	params.pos.minCutoffHz = interpolate(lowerHalf ? 2.5 : 1.5, lowerHalf ? 1.5 : 0.8);
	params.pos.beta = interpolate(lowerHalf ? 60.0 : 50.0, lowerHalf ? 50.0 : 30.0);
	params.pos.derivativeCutoffHz = 3.0;
	params.rot.minCutoffHz = interpolate(lowerHalf ? 3.0 : 2.0, lowerHalf ? 2.0 : 1.0);
	params.rot.beta = interpolate(lowerHalf ? 6.0 : 5.0, lowerHalf ? 5.0 : 3.0);
	params.rot.derivativeCutoffHz = 3.0;
	params.filterVelocity = true;
	return params;
}

PoseFilter::PoseFilter() { Reset(); }

void PoseFilter::Reset() {
	positionInitialized = rotationInitialized = false;
	lastTime = 0;
	filteredPosition = previousRawPosition = positionDerivative = filteredVelocity = {};
	filteredRotation = previousRawRotation = Quat{};
	rotationDerivative = filteredAngularVelocity = {};
}

void PoseFilter::Process(const Sample& sample, const DeviceParams& params, Output& output) {
	output = Output{};
	output.position = sample.position;
	output.rotation = sample.rotation;
	output.velocity = sample.velocity;
	output.angularVelocity = sample.angularVelocity;

	const bool validPosition = sample.positionValid && Finite(sample.position);
	const bool validRotation = sample.rotationValid && Finite(sample.rotation) && Dot(sample.rotation, sample.rotation) > 1e-24;
	if (!Finite(sample.time)) {
		Reset();
		return;
	}
	if (!validPosition) positionInitialized = false;
	if (!validRotation) rotationInitialized = false;
	if (!validPosition && !validRotation) {
		lastTime = sample.time;
		return;
	}

	const double dt = sample.time - lastTime;
	if ((positionInitialized || rotationInitialized) && (!(dt > 1e-6) || dt > kMaxGapSec)) {
		if (dt > kMaxGapSec) {
			positionInitialized = rotationInitialized = false;
		} else {
			return;
		}
	}

	const double filterDt = (dt > 1e-6 && dt <= kMaxGapSec) ? dt : 1.0 / 90.0;
	const bool velocityValid = sample.hasVelocity && Finite(sample.velocity);
	const bool angularVelocityValid = sample.hasVelocity && Finite(sample.angularVelocity);

	if (validPosition) {
		if (!positionInitialized) {
			filteredPosition = previousRawPosition = sample.position;
			positionDerivative = velocityValid ? sample.velocity : Vec3{};
			filteredVelocity = velocityValid ? sample.velocity : Vec3{};
			positionInitialized = true;
		} else {
			const Vec3 rawDerivative = Mul(Sub(sample.position, previousRawPosition), 1.0 / filterDt);
			positionDerivative = Add(positionDerivative, Mul(Sub(rawDerivative, positionDerivative), Alpha(params.pos.derivativeCutoffHz, filterDt)));
			const double speed = Length(positionDerivative);
			const double cutoff = EffectiveMinCutoff(params.pos, params) + params.pos.beta * speed;
			const double alpha = Alpha(cutoff, filterDt);
			if (params.pos.filter) filteredPosition = Add(filteredPosition, Mul(Sub(sample.position, filteredPosition), alpha));
			else filteredPosition = sample.position;
			const Vec3 rawVelocity = velocityValid ? sample.velocity : rawDerivative;
			if (params.filterVelocity && params.pos.filter) filteredVelocity = Add(filteredVelocity, Mul(Sub(rawVelocity, filteredVelocity), alpha));
			else filteredVelocity = rawVelocity;
			previousRawPosition = sample.position;
		}
		output.position = params.pos.filter ? filteredPosition : sample.position;
		output.velocity = params.filterVelocity && params.pos.filter ? filteredVelocity : (velocityValid ? sample.velocity : positionDerivative);
	}

	if (validRotation) {
		const Quat raw = Normalize(sample.rotation);
		if (!rotationInitialized) {
			filteredRotation = previousRawRotation = raw;
			rotationDerivative = angularVelocityValid ? sample.angularVelocity : Vec3{};
			filteredAngularVelocity = angularVelocityValid ? sample.angularVelocity : Vec3{};
			rotationInitialized = true;
		} else {
			Quat aligned = raw;
			if (Dot(aligned, previousRawRotation) < 0) aligned = Negate(aligned);
			const Vec3 rawDerivative = Mul(ToRotationVector(Multiply(aligned, Conjugate(previousRawRotation))), 1.0 / filterDt);
			rotationDerivative = Add(rotationDerivative, Mul(Sub(rawDerivative, rotationDerivative), Alpha(params.rot.derivativeCutoffHz, filterDt)));
			const double speed = Length(rotationDerivative);
			const double cutoff = EffectiveMinCutoff(params.rot, params) + params.rot.beta * speed;
			const double alpha = Alpha(cutoff, filterDt);
			if (params.rot.filter) filteredRotation = Slerp(filteredRotation, aligned, alpha);
			else filteredRotation = sample.rotation;
			const Vec3 rawVelocity = angularVelocityValid ? sample.angularVelocity : rawDerivative;
			if (params.filterVelocity && params.rot.filter) filteredAngularVelocity = Add(filteredAngularVelocity, Mul(Sub(rawVelocity, filteredAngularVelocity), alpha));
			else filteredAngularVelocity = rawVelocity;
			previousRawRotation = aligned;
		}
		output.rotation = params.rot.filter ? filteredRotation : sample.rotation;
		output.angularVelocity = params.filterVelocity && params.rot.filter ? filteredAngularVelocity : (angularVelocityValid ? sample.angularVelocity : rotationDerivative);
	}
	lastTime = sample.time;
}

void PoseStabilizer::SetParams(const StabilizerParams& newParams) {
	params = newParams;
	for (int device = 0; device < DeviceCount; ++device) {
		if (!params.enable || !params.device[device].enable || params.device[device].intensity <= 0.0) {
			filters[device].Reset();
			prevEnabled[device] = false;
		}
	}
}

void PoseStabilizer::ResetDevice(int device) {
	if (device >= 0 && device < DeviceCount) {
		filters[device].Reset();
		prevEnabled[device] = false;
	}
}

void PoseStabilizer::ResetAll() {
	for (int device = 0; device < DeviceCount; ++device) {
		filters[device].Reset();
		prevEnabled[device] = false;
	}
}

bool PoseStabilizer::Update(int device, const Sample& sample, Output& output) {
	if (device < 0 || device >= DeviceCount || device == DeviceHmd || !params.enable || !params.device[device].enable || params.device[device].intensity <= 0.0) {
		output = Output{};
		output.position = sample.position;
		output.rotation = sample.rotation;
		output.velocity = sample.velocity;
		output.angularVelocity = sample.angularVelocity;
		if (device >= 0 && device < DeviceCount && prevEnabled[device]) {
			filters[device].Reset();
			prevEnabled[device] = false;
		}
		return false;
	}
	prevEnabled[device] = true;
	filters[device].Process(sample, params.device[device], output);
	return true;
}

}  // namespace PoseStab