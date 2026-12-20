#pragma once

#include "Config.h"
#include "PoseSmoothingMigration.h"
#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

namespace PoseSmoothingConfigJson {

inline const nlohmann::json* Find(const nlohmann::json& object, const char* key) {
	const auto it = object.find(key);
	return it == object.end() ? nullptr : &it.value();
}

inline PoseSmoothingMigration::LegacyController ReadLegacyController(const nlohmann::json& smoothing, const char* key) {
	PoseSmoothingMigration::LegacyController controller;
	if (!smoothing.contains(key) || !smoothing[key].is_object()) return controller;
	const nlohmann::json& data = smoothing[key];
	controller.present = true;
	if (const auto* value = Find(data, "enable"); value && value->is_boolean()) {
		controller.enabledKnown = true;
		controller.enabled = value->get<bool>();
	}
	if (const auto* value = Find(data, "filterPosition"); value && value->is_boolean()) {
		controller.filterPositionKnown = true;
		controller.filterPosition = value->get<bool>();
	}
	if (const auto* value = Find(data, "filterRotation"); value && value->is_boolean()) {
		controller.filterRotationKnown = true;
		controller.filterRotation = value->get<bool>();
	}
	if (const auto* value = Find(data, "positionMinCutoffHz"); value && value->is_number()) {
		controller.positionMinCutoffKnown = true;
		controller.positionMinCutoff = value->get<double>();
	}
	if (const auto* value = Find(data, "positionBeta"); value && value->is_number()) {
		controller.positionBetaKnown = true;
		controller.positionBeta = value->get<double>();
	}
	if (const auto* value = Find(data, "rotationMinCutoffHz"); value && value->is_number()) {
		controller.rotationMinCutoffKnown = true;
		controller.rotationMinCutoff = value->get<double>();
	}
	if (const auto* value = Find(data, "rotationBeta"); value && value->is_number()) {
		controller.rotationBetaKnown = true;
		controller.rotationBeta = value->get<double>();
	}
	return controller;
}

inline PoseSmoothingMigration::LegacyConfig ReadLegacyConfig(const nlohmann::json& smoothing) {
	PoseSmoothingMigration::LegacyConfig legacy;
	if (const auto* value = Find(smoothing, "enable"); value && value->is_boolean()) {
		legacy.enabledKnown = true;
		legacy.enabled = value->get<bool>();
	}
	if (const auto* value = Find(smoothing, "intensity"); value && value->is_number()) {
		legacy.intensity = value->get<double>();
	}
	if (const auto* value = Find(smoothing, "mode"); value && value->is_string()) {
		legacy.adaptiveMode = value->get<std::string>() == "adaptive";
	}
	legacy.left = ReadLegacyController(smoothing, "leftController");
	legacy.right = ReadLegacyController(smoothing, "rightController");
	return legacy;
}

}  // namespace PoseSmoothingConfigJson

inline void parsePoseSmoothingConfig(const nlohmann::json& data, PoseSmoothingConfig& config) {
	const bool hasLegacyFields = data.contains("intensity") || data.contains("mode") ||
		data.contains("leftController") || data.contains("rightController");
	if (!data.contains("sensitivity") && hasLegacyFields) {
		const PoseSmoothingMigration::Settings migrated = PoseSmoothingMigration::Migrate(PoseSmoothingConfigJson::ReadLegacyConfig(data));
		config.enable = migrated.enable;
		config.sensitivity = migrated.sensitivity;
		return;
	}
	if (const auto* enable = PoseSmoothingConfigJson::Find(data, "enable"); enable && enable->is_boolean()) {
		config.enable = enable->get<bool>();
	}
	if (const auto* value = PoseSmoothingConfigJson::Find(data, "sensitivity"); value && value->is_number()) {
		const double sensitivity = value->get<double>();
		if (std::isfinite(sensitivity)) {
			config.sensitivity = std::clamp(sensitivity, 0.0, 100.0);
		}
	}
}