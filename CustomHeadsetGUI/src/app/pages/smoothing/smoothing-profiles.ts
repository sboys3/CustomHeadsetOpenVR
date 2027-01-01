import type { PoseSmoothingConfig } from '../../services/JsonFileDefines';

export const DEFAULT_SENSITIVITY = 0;
export const SENSITIVITY_MIN = 0;
export const SENSITIVITY_MAX = 100;

type JsonRecord = Record<string, unknown>;

function isRecord(value: unknown): value is JsonRecord {
  return value !== null && typeof value === 'object' && !Array.isArray(value);
}

function legacyLevel(controller: JsonRecord): number | undefined {
  if (controller['filterPosition'] !== true || controller['filterRotation'] !== true) return undefined;
  const keys = ['positionMinCutoffHz', 'positionBeta', 'rotationMinCutoffHz', 'rotationBeta'];
  if (!keys.every(key => typeof controller[key] === 'number' && Number.isFinite(controller[key]))) return undefined;
  const anchors = [
    { anchor: 0, values: [2.5, 60, 3.0, 6] },
    { anchor: 50, values: [1.5, 50, 2.0, 5] },
    { anchor: 100, values: [0.8, 30, 1.0, 3] },
  ];
  return anchors.find(level => level.values.every((expected, i) => Math.abs((controller[keys[i]] as number) - expected) <= 1e-9))?.anchor;
}

function legacyControllerEnabled(value: unknown): value is JsonRecord {
  return isRecord(value) && value['enable'] === true && typeof value['filterPosition'] === 'boolean' &&
    typeof value['filterRotation'] === 'boolean' && (value['filterPosition'] || value['filterRotation']);
}

/** Reduces the legacy settings object to the shared toggle and sensitivity before settings defaults are deep-merged. */
export function normalizePoseSmoothingSettings(value: unknown): PoseSmoothingConfig {
  if (!isRecord(value)) return { enable: false, sensitivity: DEFAULT_SENSITIVITY };

  const hasLegacyFields = ['intensity', 'mode', 'leftController', 'rightController']
    .some(key => Object.prototype.hasOwnProperty.call(value, key));
  if (Object.prototype.hasOwnProperty.call(value, 'sensitivity') || !hasLegacyFields) {
    return {
      enable: value['enable'] === true,
      sensitivity: typeof value['sensitivity'] === 'number' && Number.isFinite(value['sensitivity'])
        ? Math.min(SENSITIVITY_MAX, Math.max(SENSITIVITY_MIN, value['sensitivity']))
        : DEFAULT_SENSITIVITY,
    };
  }

  const left = value['leftController'];
  const right = value['rightController'];
  const intensity = typeof value['intensity'] === 'number' && Number.isFinite(value['intensity']) ? value['intensity'] : 1;
  const adaptiveMode = typeof value['mode'] === 'string' ? value['mode'] === 'adaptive' : true;
  const enable = value['enable'] === true && intensity > 0 && legacyControllerEnabled(left) && legacyControllerEnabled(right);
  let sensitivity = DEFAULT_SENSITIVITY;
  if (enable && Math.abs(intensity - 1) <= 1e-9 && adaptiveMode && isRecord(left) && isRecord(right)) {
    const leftLevel = legacyLevel(left);
    const rightLevel = legacyLevel(right);
    if (leftLevel !== undefined && rightLevel !== undefined) sensitivity = Math.min(leftLevel, rightLevel);
  }
  return { enable, sensitivity };
}

export function clampSensitivity(value: number): number {
  return Number.isFinite(value) ? Math.min(SENSITIVITY_MAX, Math.max(SENSITIVITY_MIN, value)) : DEFAULT_SENSITIVITY;
}