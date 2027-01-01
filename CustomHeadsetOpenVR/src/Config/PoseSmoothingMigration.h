#pragma once

#include <algorithm>
#include <cmath>

namespace PoseSmoothingMigration {

struct LegacyController {
	bool present = false;
	bool enabledKnown = false;
	bool enabled = false;
	bool filterPositionKnown = false;
	bool filterPosition = false;
	bool filterRotationKnown = false;
	bool filterRotation = false;
	bool positionMinCutoffKnown = false;
	double positionMinCutoff = 0.0;
	bool positionBetaKnown = false;
	double positionBeta = 0.0;
	bool rotationMinCutoffKnown = false;
	double rotationMinCutoff = 0.0;
	bool rotationBetaKnown = false;
	double rotationBeta = 0.0;
};

struct LegacyConfig {
	bool enabledKnown = false;
	bool enabled = false;
	double intensity = 1.0;
	bool adaptiveMode = true;
	LegacyController left;
	LegacyController right;
};

struct Settings {
	bool enable = false;
	double sensitivity = 0.0;
};

enum class Level { Light, Medium, Strong, Unknown };

static inline bool Near(double actual, double expected) {
	return std::isfinite(actual) && std::fabs(actual - expected) <= 1e-9;
}

static inline Level RecognizeLevel(const LegacyController& controller) {
	if (!controller.filterPositionKnown || !controller.filterPosition || !controller.filterRotationKnown || !controller.filterRotation ||
		!controller.positionMinCutoffKnown || !controller.positionBetaKnown || !controller.rotationMinCutoffKnown || !controller.rotationBetaKnown) {
		return Level::Unknown;
	}
	if (Near(controller.positionMinCutoff, 2.5) && Near(controller.positionBeta, 60.0) &&
		Near(controller.rotationMinCutoff, 3.0) && Near(controller.rotationBeta, 6.0)) return Level::Light;
	if (Near(controller.positionMinCutoff, 1.5) && Near(controller.positionBeta, 50.0) &&
		Near(controller.rotationMinCutoff, 2.0) && Near(controller.rotationBeta, 5.0)) return Level::Medium;
	if (Near(controller.positionMinCutoff, 0.8) && Near(controller.positionBeta, 30.0) &&
		Near(controller.rotationMinCutoff, 1.0) && Near(controller.rotationBeta, 3.0)) return Level::Strong;
	return Level::Unknown;
}

static inline double Anchor(Level level) {
	switch (level) {
	case Level::Light: return 0.0;
	case Level::Medium: return 50.0;
	case Level::Strong: return 100.0;
	default: return 0.0;
	}
}

static inline Settings Migrate(const LegacyConfig& legacy) {
	Settings migrated;
	const auto hasReliableEnabledFilter = [](const LegacyController& controller) {
		return controller.present && controller.enabledKnown && controller.enabled && controller.filterPositionKnown &&
			controller.filterRotationKnown && (controller.filterPosition || controller.filterRotation);
	};
	if (!legacy.enabledKnown || !legacy.enabled || legacy.intensity <= 0.0 ||
		!hasReliableEnabledFilter(legacy.left) || !hasReliableEnabledFilter(legacy.right)) {
		return migrated;
	}

	migrated.enable = true;
	const Level leftLevel = RecognizeLevel(legacy.left);
	const Level rightLevel = RecognizeLevel(legacy.right);
	if (Near(legacy.intensity, 1.0) && legacy.adaptiveMode && leftLevel != Level::Unknown && rightLevel != Level::Unknown) {
		migrated.sensitivity = std::min(Anchor(leftLevel), Anchor(rightLevel));
	}
	return migrated;
}

}  // namespace PoseSmoothingMigration