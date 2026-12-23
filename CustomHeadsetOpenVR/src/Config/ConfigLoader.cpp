#include "ConfigLoader.h"
#include <map>
#include <thread>
#include <fstream>
#include <filesystem>
#include <chrono>
#include "nlohmann/json.hpp"
#include "../Driver/DriverLog.h"
#include "ConfigSocketServer.h"
#include "../Distortion/DistortionProfileConstructor.h"
#ifdef _WIN32
#include "Windows.h"
#else
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <cstring>
#endif

using json = nlohmann::json;
using ordered_json = nlohmann::ordered_json;


std::string ConfigLoader::GetConfigFolder(){
	std::string configFolder = "CustomHeadset";
	#ifdef VENDOR_PIMAX
	configFolder = "Pimax/CustomHeadset";
	#endif
	#ifdef _WIN32
	char* appdataPath = std::getenv("APPDATA");
	std::string configPath = appdataPath == nullptr ? "./" : (std::string(appdataPath) + "/" + configFolder + "/");
	#elif __linux__
	char* appdataPath = std::getenv("HOME");
	std::string configPath = appdataPath == nullptr ? "./" : (std::string(appdataPath) + "/.config/" + configFolder + "/");
	#endif
	return configPath;
}

void parseBaseHeadsetConfig(json headsetData, Config::BaseHeadsetConfig& headsetConfig){
	if(headsetData["enable"].is_boolean()){
		headsetConfig.enable = headsetData["enable"].get<bool>();
	}
	if(headsetData["displayName"].is_string()){
		headsetConfig.displayName = headsetData["displayName"].get<std::string>();
	}
	if(headsetData["ipd"].is_number()){
		headsetConfig.ipd = headsetData["ipd"].get<double>();
	}
	if(headsetData["ipdOffset"].is_number()){
		headsetConfig.ipdOffset = headsetData["ipdOffset"].get<double>();
	}
	if(headsetData["hardwareIpd"].is_boolean()){
		headsetConfig.hardwareIpd = headsetData["hardwareIpd"].get<bool>();
	}
	if(headsetData["horizontalIPDOffset"].is_number()){
		headsetConfig.horizontalIPDOffset = headsetData["horizontalIPDOffset"].get<double>();
	}
	if(headsetData["blackLevel"].is_number()){
		headsetConfig.blackLevel = headsetData["blackLevel"].get<double>();
	}
	if(headsetData["colorMultiplier"].is_object()){
		ConfigColor &colorMultiplier = headsetConfig.colorMultiplier;
		if(headsetData["colorMultiplier"]["r"].is_number()){ colorMultiplier.r = headsetData["colorMultiplier"]["r"].get<double>(); }
		if(headsetData["colorMultiplier"]["g"].is_number()){ colorMultiplier.g = headsetData["colorMultiplier"]["g"].get<double>(); }
		if(headsetData["colorMultiplier"]["b"].is_number()){ colorMultiplier.b = headsetData["colorMultiplier"]["b"].get<double>(); }
	}
	if(headsetData["distortionProfile"].is_string()){
		headsetConfig.distortionProfile = headsetData["distortionProfile"].get<std::string>();
	}
	if(headsetData["distortionZoom"].is_number()){
		headsetConfig.distortionZoom = headsetData["distortionZoom"].get<double>();
	}
	if(headsetData["fovZoom"].is_number()){
		headsetConfig.fovZoom = headsetData["fovZoom"].get<double>();
	}
	if(headsetData["flatFovZoom"].is_number()){
		headsetConfig.flatFovZoom = headsetData["flatFovZoom"].get<double>();
	}
	if(headsetData["subpixelShift"].is_number()){
		headsetConfig.subpixelShift = headsetData["subpixelShift"].get<double>();
	}
	if(headsetData["subpixelOffsets"].is_array()){
		headsetConfig.subpixelOffsets = headsetData["subpixelOffsets"].get<std::vector<double>>();
	}
	if(headsetData["resolutionX"].is_number()){
		headsetConfig.resolutionX = headsetData["resolutionX"].get<int>();
	}
	if(headsetData["resolutionY"].is_number()){
		headsetConfig.resolutionY = headsetData["resolutionY"].get<int>();
	}
	if(headsetData["displayRotation"].is_number()){
		headsetConfig.displayRotation = headsetData["displayRotation"].get<int>();
	}
	if(headsetData["maxFovX"].is_number()){
		headsetConfig.maxFovX = headsetData["maxFovX"].get<double>();
	}
	if(headsetData["maxFovY"].is_number()){
		headsetConfig.maxFovY = headsetData["maxFovY"].get<double>();
	}
	if(headsetData["advancedFovLimits"].is_boolean()){
		headsetConfig.advancedFovLimits = headsetData["advancedFovLimits"].get<bool>();
	}
	if(headsetData["maxFovOuter"].is_number()){
		headsetConfig.maxFovOuter = headsetData["maxFovOuter"].get<double>();
	}
	if(headsetData["maxFovInner"].is_number()){
		headsetConfig.maxFovInner = headsetData["maxFovInner"].get<double>();
	}
	if(headsetData["maxFovTop"].is_number()){
		headsetConfig.maxFovTop = headsetData["maxFovTop"].get<double>();
	}
	if(headsetData["maxFovBottom"].is_number()){
		headsetConfig.maxFovBottom = headsetData["maxFovBottom"].get<double>();
	}
	if(headsetData["distortionMeshResolution"].is_number()){
		headsetConfig.distortionMeshResolution = headsetData["distortionMeshResolution"].get<int>();
	}
	if(headsetData["fovBurnInPrevention"].is_boolean()){
		headsetConfig.fovBurnInPrevention = headsetData["fovBurnInPrevention"].get<bool>();
	}
	if(headsetData["fovClamping"].is_boolean()){
		headsetConfig.fovClamping = headsetData["fovClamping"].get<bool>();
	}
	if(headsetData["distortionProfileDeviceType"].is_string()){
		headsetConfig.distortionProfileDeviceType = headsetData["distortionProfileDeviceType"].get<std::string>();
	}
	if(headsetData["renderResolutionMultiplierX"].is_number()){
		headsetConfig.renderResolutionMultiplierX = headsetData["renderResolutionMultiplierX"].get<double>();
	}
	if(headsetData["renderResolutionMultiplierY"].is_number()){
		headsetConfig.renderResolutionMultiplierY = headsetData["renderResolutionMultiplierY"].get<double>();
	}
	if(headsetData["superSamplingFilterPercent"].is_number()){
		headsetConfig.superSamplingFilterPercent = headsetData["superSamplingFilterPercent"].get<double>();
	}
	if(headsetData["secondsFromVsyncToPhotons"].is_number()){
		headsetConfig.secondsFromVsyncToPhotons = headsetData["secondsFromVsyncToPhotons"].get<double>();
	}
	if(headsetData["secondsFromPhotonsToVblank"].is_number()){
		headsetConfig.secondsFromPhotonsToVblank = headsetData["secondsFromPhotonsToVblank"].get<double>();
	}
	if(headsetData["eyeRotation"].is_number()){
		headsetConfig.eyeRotation = headsetData["eyeRotation"].get<double>();
	}
	if(headsetData["autoEyeRotation"].is_boolean()){
		headsetConfig.autoEyeRotation = headsetData["autoEyeRotation"].get<bool>();
	}
	if(headsetData["disableEye"].is_number()){
		headsetConfig.disableEye = headsetData["disableEye"].get<int>();
	}
	if(headsetData["disableEyeDecreaseFov"].is_boolean()){
		headsetConfig.disableEyeDecreaseFov = headsetData["disableEyeDecreaseFov"].get<bool>();
	}
	if(headsetData["useViveBluetooth"].is_boolean()){
		headsetConfig.useViveBluetooth = headsetData["useViveBluetooth"].get<bool>();
	}
	if(headsetData["directMode"].is_boolean()){
		headsetConfig.directMode = headsetData["directMode"].get<bool>();
	}
	if(headsetData["replaceIcons"].is_boolean()){
		headsetConfig.replaceIcons = headsetData["replaceIcons"].get<bool>();
	}
	if(headsetData["edidVendorIdOverride"].is_number()){
		headsetConfig.edidVendorIdOverride = headsetData["edidVendorIdOverride"].get<int>();
	}
	if(headsetData["edidProductIdOverride"].is_number()){
		headsetConfig.edidProductIdOverride = headsetData["edidProductIdOverride"].get<int>();
	}
	if(headsetData["dscVersion"].is_number()){
		headsetConfig.dscVersion = headsetData["dscVersion"].get<int>();
	}
	if(headsetData["dscSliceCount"].is_number()){
		headsetConfig.dscSliceCount = headsetData["dscSliceCount"].get<int>();
	}
	if(headsetData["dscBPPx16"].is_number()){
		headsetConfig.dscBPPx16 = headsetData["dscBPPx16"].get<int>();
	}
	if(headsetData["forceEnable"].is_boolean()){
		headsetConfig.forceEnable = headsetData["forceEnable"].get<bool>();
	}
	if(headsetData["parallelProjection"].is_boolean()){
		headsetConfig.parallelProjection = headsetData["parallelProjection"].get<bool>();
	}
	if(headsetData["enableEyeTracking"].is_boolean()){
		headsetConfig.enableEyeTracking = headsetData["enableEyeTracking"].get<bool>();
	}
	if(headsetData["proximitySensorType"].is_number()){
		headsetConfig.proximitySensorType = static_cast<Config::ProximitySensorType>(headsetData["proximitySensorType"].get<int>());
	}
	
	if(json& hiddenAreaJson = headsetData["hiddenArea"]; hiddenAreaJson.is_object()){
		auto& newHiddenArea = headsetConfig.hiddenArea;
		if(hiddenAreaJson["enable"].is_boolean()){ newHiddenArea.enable = hiddenAreaJson["enable"].get<bool>(); }
		if(hiddenAreaJson["testMode"].is_boolean()){ newHiddenArea.testMode = hiddenAreaJson["testMode"].get<bool>(); }
		if(hiddenAreaJson["detailLevel"].is_number()){ newHiddenArea.detailLevel = hiddenAreaJson["detailLevel"].get<int>(); }
		if(hiddenAreaJson["radiusTopOuter"].is_number()){ newHiddenArea.radiusTopOuter = hiddenAreaJson["radiusTopOuter"].get<double>(); }
		if(hiddenAreaJson["radiusTopInner"].is_number()){ newHiddenArea.radiusTopInner = hiddenAreaJson["radiusTopInner"].get<double>(); }
		if(hiddenAreaJson["radiusBottomInner"].is_number()){ newHiddenArea.radiusBottomInner = hiddenAreaJson["radiusBottomInner"].get<double>(); }
		if(hiddenAreaJson["radiusBottomOuter"].is_number()){ newHiddenArea.radiusBottomOuter = hiddenAreaJson["radiusBottomOuter"].get<double>(); }
		if(hiddenAreaJson["autoHiddenArea"].is_boolean()){ newHiddenArea.autoHiddenArea = hiddenAreaJson["autoHiddenArea"].get<bool>(); }
	}
	if(json& stationaryDimmingJson = headsetData["stationaryDimming"]; stationaryDimmingJson.is_object()){
		auto& newStationaryDimming = headsetConfig.stationaryDimming;
		if(stationaryDimmingJson["enable"].is_boolean()){ newStationaryDimming.enable = stationaryDimmingJson["enable"].get<bool>(); }
		if(stationaryDimmingJson["movementThreshold"].is_number()){ newStationaryDimming.movementThreshold = stationaryDimmingJson["movementThreshold"].get<double>(); }
		if(stationaryDimmingJson["movementTime"].is_number()){ newStationaryDimming.movementTime = stationaryDimmingJson["movementTime"].get<double>(); }
		if(stationaryDimmingJson["dimBrightnessPercent"].is_number()){ newStationaryDimming.dimBrightnessPercent = stationaryDimmingJson["dimBrightnessPercent"].get<double>(); }
		if(stationaryDimmingJson["dimSeconds"].is_number()){ newStationaryDimming.dimSeconds = stationaryDimmingJson["dimSeconds"].get<double>(); }
		if(stationaryDimmingJson["brightenSeconds"].is_number()){ newStationaryDimming.brightenSeconds = stationaryDimmingJson["brightenSeconds"].get<double>(); }
	}
	// Handle Pimax-specific config via runtime type check
	if(Config::PimaxHeadsetConfig* pimaxConfig = dynamic_cast<Config::PimaxHeadsetConfig*>(&headsetConfig)){
		if(headsetData["recenterPimaxPlayspace"].is_boolean()){
			pimaxConfig->recenterPimaxPlayspace = headsetData["recenterPimaxPlayspace"].get<bool>();
		}
		if(headsetData["enablePimaxPassthrough"].is_boolean()){
			pimaxConfig->enablePimaxPassthrough = headsetData["enablePimaxPassthrough"].get<bool>();
		}
		if(headsetData["forcePimaxPassthrough"].is_boolean()){
			pimaxConfig->forcePimaxPassthrough = headsetData["forcePimaxPassthrough"].get<bool>();
		}
		if(headsetData["enablePimaxHandTracking"].is_boolean()){
			pimaxConfig->enablePimaxHandTracking = headsetData["enablePimaxHandTracking"].get<bool>();
		}
		if(headsetData["pimaxLegacyHandTrackingInput"].is_boolean()){
			pimaxConfig->pimaxLegacyHandTrackingInput = headsetData["pimaxLegacyHandTrackingInput"].get<bool>();
		}
	}
}

// Helper to free override data pointers in a vector of LighthouseOverride
void freeLighthouseOverrides(std::vector<Config::LighthouseOverride>& overrides){
	for(auto& override : overrides){
		if(override.overrideData != nullptr){
			delete static_cast<ordered_json*>(override.overrideData);
			override.overrideData = nullptr;
		}
	}
}

// recursively merge override json on top of base json (copied from HidModifier)
template<typename JsonType>
static void mergeJson(JsonType& base, const JsonType& override) {
    for (auto it = override.begin(); it != override.end(); ++it) {
        if (base.contains(it.key()) && base[it.key()].is_object() && it.value().is_object()) {
            mergeJson(base[it.key()], it.value());
        } else {
            base[it.key()] = it.value();
        }
    }
}

void ConfigLoader::ParseConfig(){
	// acquire driverConfig.configLock for the duration of this function
	// std::lock_guard<std::mutex> lock(driverConfig.configLock);
	// get file at APPDATA/Roaming/CustomHeadset/settings.json
	std::string configPath = GetConfigFolder() + "settings.json";
	std::ifstream configFile(configPath);
	if(!configFile.is_open()){
		if(!hasLoggedConfigFileNotFound){
			hasLoggedConfigFileNotFound = true;
			DriverLog("Config file not found at %s, using default settings.", configPath.c_str());
		}
		return;
	}
	DriverLog("Loading config file from %s", configPath.c_str());
	try{
		// parse with support for comments
		json data = json::parse(configFile, nullptr, true, true);
		// merge in config overrides from socket clients on top of the settings from disk
		{
			std::lock_guard<std::mutex> lock(configOverridesLock);
			for(auto& overridePair : configOverrides){
				if(overridePair.second != nullptr){
					mergeJson(data, *static_cast<json*>(overridePair.second));
					// std::string jsonString = static_cast<json*>(overridePair.second)->dump();
					// DriverLog("merging in json %s", jsonString.c_str());
				}
			}
		}
		Config newConfig = {};
		if(data["meganeX8K"].is_object()){
			json headsetData = data["meganeX8K"];
			parseBaseHeadsetConfig(headsetData, newConfig.meganeX8K);
		}
		if(data["dreamAir"].is_object()){
			json headsetData = data["dreamAir"];
			parseBaseHeadsetConfig(headsetData, newConfig.dreamAir);
		}
		if(data["dreamAirSE"].is_object()){
			json headsetData = data["dreamAirSE"];
			parseBaseHeadsetConfig(headsetData, newConfig.dreamAirSE);
		}
		if(data["crystalSuper50PPD"].is_object()){
			json headsetData = data["crystalSuper50PPD"];
			parseBaseHeadsetConfig(headsetData, newConfig.crystalSuper50PPD);
		}
		if(data["crystalSuper57PPD"].is_object()){
			json headsetData = data["crystalSuper57PPD"];
			parseBaseHeadsetConfig(headsetData, newConfig.crystalSuper57PPD);
		}
		if(data["crystalSuperUltrawide"].is_object()){
			json headsetData = data["crystalSuperUltrawide"];
			parseBaseHeadsetConfig(headsetData, newConfig.crystalSuperUltrawide);
		}
		if(data["crystalSuperMicroOLED"].is_object()){
			json headsetData = data["crystalSuperMicroOLED"];
			parseBaseHeadsetConfig(headsetData, newConfig.crystalSuperMicroOLED);
		}
		if(data["crystalLight"].is_object()){
			json headsetData = data["crystalLight"];
			parseBaseHeadsetConfig(headsetData, newConfig.crystalLight);
		}
		if(data["crystalOG"].is_object()){
			json headsetData = data["crystalOG"];
			parseBaseHeadsetConfig(headsetData, newConfig.crystalOG);
		}
		if(data["pimax5KSuper"].is_object()){
			json headsetData = data["pimax5KSuper"];
			parseBaseHeadsetConfig(headsetData, newConfig.pimax5KSuper);
		}
		if(data["pimax5KPlus"].is_object()){
			json headsetData = data["pimax5KPlus"];
			parseBaseHeadsetConfig(headsetData, newConfig.pimax5KPlus);
		}
		if(data["pimax8KX"].is_object()){
			json headsetData = data["pimax8KX"];
			parseBaseHeadsetConfig(headsetData, newConfig.pimax8KX);
		}
		if(data["pimax8KPlus"].is_object()){
			json headsetData = data["pimax8KPlus"];
			parseBaseHeadsetConfig(headsetData, newConfig.pimax8KPlus);
		}
		if(data["pimaxArtisan"].is_object()){
			json headsetData = data["pimaxArtisan"];
			parseBaseHeadsetConfig(headsetData, newConfig.pimaxArtisan);
		}
		if(data["pimaxGeneric"].is_object()){
			json headsetData = data["pimaxGeneric"];
			parseBaseHeadsetConfig(headsetData, newConfig.pimaxGeneric);
		}
		if(data["generalHeadset"].is_object()){
			json generalHeadsetData = data["generalHeadset"];
			if(generalHeadsetData["useViveBluetooth"].is_boolean()){
				newConfig.generalHeadset.useViveBluetooth = generalHeadsetData["useViveBluetooth"].get<bool>();
			}
			if(generalHeadsetData["lighthouseCalibrationDeviceOverride"].is_string()){
				newConfig.generalHeadset.lighthouseCalibrationDeviceOverride = generalHeadsetData["lighthouseCalibrationDeviceOverride"].get<std::string>();
			}
			if(generalHeadsetData["renderResolutionMultiplierX"].is_number()){
				newConfig.generalHeadset.renderResolutionMultiplierX = generalHeadsetData["renderResolutionMultiplierX"].get<double>();
			}
			if(generalHeadsetData["renderResolutionMultiplierY"].is_number()){
				newConfig.generalHeadset.renderResolutionMultiplierY = generalHeadsetData["renderResolutionMultiplierY"].get<double>();
			}
		}
		if(data["customShader"].is_object()){
			json customShaderData = data["customShader"];
			if(customShaderData["enable"].is_boolean()){
				newConfig.customShader.enable = customShaderData["enable"].get<bool>();
			}
			if(customShaderData["enableForMeganeX8K"].is_boolean()){
				newConfig.customShader.enableForMeganeX8K = customShaderData["enableForMeganeX8K"].get<bool>();
			}
			if(customShaderData["enableForPimax"].is_boolean()){
				newConfig.customShader.enableForPimax = customShaderData["enableForPimax"].get<bool>();
			}
			if(customShaderData["enableForOther"].is_boolean()){
				newConfig.customShader.enableForOther = customShaderData["enableForOther"].get<bool>();
			}
			if(customShaderData["contrast"].is_number()){
				newConfig.customShader.contrast = customShaderData["contrast"].get<double>();
			}
			if(customShaderData["contrastMidpoint"].is_number()){
				newConfig.customShader.contrastMidpoint = customShaderData["contrastMidpoint"].get<double>();
			}
			if(customShaderData["contrastLinear"].is_boolean()){
				newConfig.customShader.contrastLinear = customShaderData["contrastLinear"].get<bool>();
			}
			if(customShaderData["contrastPerEye"].is_boolean()){
				newConfig.customShader.contrastPerEye = customShaderData["contrastPerEye"].get<bool>();
			}
			if(customShaderData["contrastPerEyeLinear"].is_boolean()){
				newConfig.customShader.contrastPerEyeLinear = customShaderData["contrastPerEyeLinear"].get<bool>();
			}
			if(customShaderData["contrastLeft"].is_number()){
				newConfig.customShader.contrastLeft = customShaderData["contrastLeft"].get<double>();
			}
			if(customShaderData["contrastMidpointLeft"].is_number()){
				newConfig.customShader.contrastMidpointLeft = customShaderData["contrastMidpointLeft"].get<double>();
			}
			if(customShaderData["contrastRight"].is_number()){
				newConfig.customShader.contrastRight = customShaderData["contrastRight"].get<double>();
			}
			if(customShaderData["contrastMidpointRight"].is_number()){
				newConfig.customShader.contrastMidpointRight = customShaderData["contrastMidpointRight"].get<double>();
			}
			if(customShaderData["saturation"].is_number()){
				newConfig.customShader.saturation = customShaderData["saturation"].get<double>();
			}
			if(customShaderData["gamma"].is_number()){
				newConfig.customShader.gamma = customShaderData["gamma"].get<double>();
			}
			if(customShaderData["subpixelShift"].is_boolean()){
				newConfig.customShader.subpixelShift = customShaderData["subpixelShift"].get<bool>();
			}
			if(customShaderData["disableMuraCorrection"].is_boolean()){
				newConfig.customShader.disableMuraCorrection = customShaderData["disableMuraCorrection"].get<bool>();
			}
			if(customShaderData["disableBlackLevels"].is_boolean()){
				newConfig.customShader.disableBlackLevels = customShaderData["disableBlackLevels"].get<bool>();
			}
			if(customShaderData["srgbColorCorrection"].is_boolean()){
				newConfig.customShader.srgbColorCorrection = customShaderData["srgbColorCorrection"].get<bool>();
			}
			if(customShaderData["srgbWhitePointCorrection"].is_boolean()){
				newConfig.customShader.srgbWhitePointCorrection = customShaderData["srgbWhitePointCorrection"].get<bool>();
			}
			if(customShaderData["srgbColorCorrectionMatrix"].is_array()){
				newConfig.customShader.srgbColorCorrectionMatrix = customShaderData["srgbColorCorrectionMatrix"].get<std::vector<double>>();
			}
			if(customShaderData["lensColorCorrection"].is_boolean()){
				newConfig.customShader.lensColorCorrection = customShaderData["lensColorCorrection"].get<bool>();
			}
			if(customShaderData["dither10Bit"].is_boolean()){
				newConfig.customShader.dither10Bit = customShaderData["dither10Bit"].get<bool>();
			}
			if(customShaderData["enableFilterForOverlay"].is_boolean()){
				newConfig.customShader.enableFilterForOverlay = customShaderData["enableFilterForOverlay"].get<bool>();
			}
			if(customShaderData["enableFilterForDashboard"].is_boolean()){
				newConfig.customShader.enableFilterForDashboard = customShaderData["enableFilterForDashboard"].get<bool>();
			}
			if(customShaderData["samplingFilter"].is_string()){
				newConfig.customShader.samplingFilter = customShaderData["samplingFilter"].get<std::string>();
			}
			if(customShaderData["samplingFilterHorizontalPercent"].is_number()){
				newConfig.customShader.samplingFilterHorizontalPercent = customShaderData["samplingFilterHorizontalPercent"].get<double>();
			}
			if(customShaderData["samplingFilterVerticalPercent"].is_number()){
				newConfig.customShader.samplingFilterVerticalPercent = customShaderData["samplingFilterVerticalPercent"].get<double>();
			}
			if(customShaderData["samplingFilterFXAA2SharpenStrength"].is_number()){
				newConfig.customShader.samplingFilterFXAA2SharpenStrength = customShaderData["samplingFilterFXAA2SharpenStrength"].get<double>();
			}
			if(customShaderData["samplingFilterFXAA2SharpenClamp"].is_number()){
				newConfig.customShader.samplingFilterFXAA2SharpenClamp = customShaderData["samplingFilterFXAA2SharpenClamp"].get<double>();
			}
			if(customShaderData["samplingFilterFXAA2CASStrength"].is_number()){
				newConfig.customShader.samplingFilterFXAA2CASStrength = customShaderData["samplingFilterFXAA2CASStrength"].get<double>();
			}
			if(customShaderData["samplingFilterFXAA2CASContrast"].is_number()){
				newConfig.customShader.samplingFilterFXAA2CASContrast = customShaderData["samplingFilterFXAA2CASContrast"].get<double>();
			}
			if(customShaderData["samplingFilterLumaSharpenStrength"].is_number()){
				newConfig.customShader.samplingFilterLumaSharpenStrength = customShaderData["samplingFilterLumaSharpenStrength"].get<double>();
			}
			if(customShaderData["samplingFilterLumaSharpenClamp"].is_number()){
				newConfig.customShader.samplingFilterLumaSharpenClamp = customShaderData["samplingFilterLumaSharpenClamp"].get<double>();
			}
			if(customShaderData["samplingFilterLumaSharpenPattern"].is_number()){
				newConfig.customShader.samplingFilterLumaSharpenPattern = customShaderData["samplingFilterLumaSharpenPattern"].get<int>();
			}
			if(customShaderData["samplingFilterLumaSharpenRadius"].is_number()){
				newConfig.customShader.samplingFilterLumaSharpenRadius = customShaderData["samplingFilterLumaSharpenRadius"].get<double>();
			}
 			if(customShaderData["samplingFilterCASStrength"].is_number()){
 				newConfig.customShader.samplingFilterCASStrength = customShaderData["samplingFilterCASStrength"].get<double>();
 			}
			if(customShaderData["samplingFilterCASContrast"].is_number()){
				newConfig.customShader.samplingFilterCASContrast = customShaderData["samplingFilterCASContrast"].get<double>();
			}
			if(customShaderData["colorMultiplier"].is_object()){
				ConfigColor &colorMultiplier = newConfig.customShader.colorMultiplier;
				if(customShaderData["colorMultiplier"]["r"].is_number()){ colorMultiplier.r = customShaderData["colorMultiplier"]["r"].get<double>(); }
				if(customShaderData["colorMultiplier"]["g"].is_number()){ colorMultiplier.g = customShaderData["colorMultiplier"]["g"].get<double>(); }
				if(customShaderData["colorMultiplier"]["b"].is_number()){ colorMultiplier.b = customShaderData["colorMultiplier"]["b"].get<double>(); }
			}
			if(customShaderData["enablePackedFoveation"].is_boolean()){
				newConfig.customShader.enablePackedFoveation = customShaderData["enablePackedFoveation"].get<bool>();
			}
			if(customShaderData["packedFoveationDataThreshold"].is_number()){
				newConfig.customShader.packedFoveationDataThreshold = customShaderData["packedFoveationDataThreshold"].get<double>();
			}
			if(customShaderData["packedFoveationDisableForInvalidData"].is_boolean()){
				newConfig.customShader.packedFoveationDisableForInvalidData = customShaderData["packedFoveationDisableForInvalidData"].get<bool>();
			}
			if(customShaderData["packedFoveationFovX"].is_number()){
				newConfig.customShader.packedFoveationFovX = customShaderData["packedFoveationFovX"].get<double>();
			}
			if(customShaderData["packedFoveationFovY"].is_number()){
				newConfig.customShader.packedFoveationFovY = customShaderData["packedFoveationFovY"].get<double>();
			}
			if(customShaderData["packedFoveationCenterSizeX"].is_number()){
				newConfig.customShader.packedFoveationCenterSizeX = customShaderData["packedFoveationCenterSizeX"].get<double>();
			}
			if(customShaderData["packedFoveationCenterSizeY"].is_number()){
				newConfig.customShader.packedFoveationCenterSizeY = customShaderData["packedFoveationCenterSizeY"].get<double>();
			}
			if(customShaderData["packedFoveationCentered"].is_boolean()){
				newConfig.customShader.packedFoveationCentered = customShaderData["packedFoveationCentered"].get<bool>();
			}
			if(customShaderData["packedFoveationGridCount"].is_number()){
				newConfig.customShader.packedFoveationGridCount = customShaderData["packedFoveationGridCount"].get<int>();
			}
			if(customShaderData["packedFoveationCellPadding"].is_number()){
				newConfig.customShader.packedFoveationCellPadding = customShaderData["packedFoveationCellPadding"].get<double>();
			}
			if(customShaderData["packedFoveationFoveaPadding"].is_number()){
				newConfig.customShader.packedFoveationFoveaPadding = customShaderData["packedFoveationFoveaPadding"].get<double>();
			}
			if(customShaderData["packedFoveationFoveaTransition"].is_number()){
				newConfig.customShader.packedFoveationFoveaTransition = customShaderData["packedFoveationFoveaTransition"].get<double>();
			}
			if(customShaderData["packedFoveationDataPixelSize"].is_number()){
				newConfig.customShader.packedFoveationDataPixelSize = customShaderData["packedFoveationDataPixelSize"].get<int>();
			}
			if (customShaderData["softClipEnabled"].is_boolean()) {
				newConfig.customShader.softClipEnabled = customShaderData["softClipEnabled"].get<bool>();
			}
			if (customShaderData["softClipPoint"].is_number()) {
				newConfig.customShader.softClipPoint = customShaderData["softClipPoint"].get<double>();
			}
			if (customShaderData["softClipStrength"].is_number()) {
				newConfig.customShader.softClipStrength = customShaderData["softClipStrength"].get<double>();
			}
		}
		if(data["forceTracking"].is_boolean()){
			newConfig.forceTracking = data["forceTracking"].get<bool>();
		}
		if(data["forceTrackingHeadsetOnly"].is_boolean()){
			newConfig.forceTrackingHeadsetOnly = data["forceTrackingHeadsetOnly"].get<bool>();
		}
		if(data["takeCompositorScreenshots"].is_boolean()){
			newConfig.takeCompositorScreenshots = data["takeCompositorScreenshots"].get<bool>();
		}
		if(data["enableRenderDocServerFrameCapture"].is_boolean()){
			newConfig.enableRenderDocServerFrameCapture = data["enableRenderDocServerFrameCapture"].get<bool>();
		}
		if(data["onlyHandlePrivateFunctionality"].is_boolean()){
			newConfig.onlyHandlePrivateFunctionality = data["onlyHandlePrivateFunctionality"].get<bool>();
		}
		// if(data["watchDistortionProfiles"].is_boolean()){
		// 	newConfig.watchDistortionProfiles = data["watchDistortionProfiles"].get<bool>();
		// }
		if(data["lighthouseOverrides"].is_array()){
			for(json overrideEntry : data["lighthouseOverrides"]){
				Config::LighthouseOverride override;
				if(overrideEntry["targetName"].is_string()){
					override.targetName = overrideEntry["targetName"].get<std::string>();
				}
				if(overrideEntry["targetSerial"].is_string()){
					override.targetSerial = overrideEntry["targetSerial"].get<std::string>();
				}
				if(overrideEntry["override"].is_object()){
					override.overrideData = new ordered_json(overrideEntry["override"]);
				}
				newConfig.lighthouseOverrides.push_back(override);
			}
		}
		if(data["serialBlacklist"].is_array()){
			newConfig.serialBlacklist = data["serialBlacklist"].get<std::vector<std::string>>();
		}
		// write to global config
		{
			std::lock_guard<std::mutex> lock(driverConfigLock);
			Config oldConfig = driverConfig;
			driverConfigOld = driverConfig;
			driverConfig = newConfig;
			freeLighthouseOverrides(oldConfig.lighthouseOverrides);
		}
		// wake the socket server event monitor so it sends the current state events to clients
		configSocketServer.BroadcastStateEvents();
	}catch(const std::exception& e){
		DriverLog("Failed to parse config file: %s", e.what());
		return;
	}
}

DistortionProfileConfig ConfigLoader::ParseDistortionConfig(std::string name){
	std::string profilePath = GetConfigFolder() + "Distortion/" + name + ".json";
	std::ifstream configFile(profilePath);
	if(!configFile.is_open()){
		DriverLog("Distortion profile not found at %s", profilePath.c_str());
		return {};
	}
	DriverLog("Loading distortion profile from %s", profilePath.c_str());
	try{
		// parse with support for comments
		json data = json::parse(configFile, nullptr, true, true);
		DistortionProfileConfig profile = {};
		profile.modifiedTime = std::chrono::duration<double>(std::filesystem::last_write_time(profilePath).time_since_epoch()).count();
		profile.name = name;
		if(data["description"].is_string()){
			profile.description = data["description"].get<std::string>();
		}
		if(data["type"].is_string()){
			profile.type = data["type"].get<std::string>();
		}
		if(data["distortions"].is_array()){
			profile.distortions = data["distortions"].get<std::vector<double>>();
		}
		if(data["distortionsRed"].is_array()){
			profile.distortionsRed = data["distortionsRed"].get<std::vector<double>>();
		}
		if(data["distortionsBlue"].is_array()){
			profile.distortionsBlue = data["distortionsBlue"].get<std::vector<double>>();
		}
		if(data["offsetX"].is_number()){
			profile.offsetX = data["offsetX"].get<double>();
		}
		if(data["offsetY"].is_number()){
			profile.offsetY = data["offsetY"].get<double>();
		}
		if(data["legacySmoothing"].is_boolean()){
			profile.legacySmoothing = data["legacySmoothing"].get<bool>();
		}
		if(data["smoothAmount"].is_number()){
			profile.smoothAmount = data["smoothAmount"].get<double>();
		}
		if(data["eyeRotationOffset"].is_number()){
			profile.eyeRotationOffset = data["eyeRotationOffset"].get<double>();
		}
		return profile;
	}catch(const std::exception& e){
		DriverLog("Failed to parse distortion profile: %s", e.what());
		return {};
	}
}

ordered_json baseHeadsetInfo(Config::BaseHeadsetConfig& headsetConfig){
	ordered_json result = {
		{"enable", headsetConfig.enable},
		{"displayName", headsetConfig.displayName},
		{"ipd", headsetConfig.ipd},
		{"ipdOffset", headsetConfig.ipdOffset},
		{"hardwareIpd", headsetConfig.hardwareIpd},
		{"horizontalIPDOffset", headsetConfig.horizontalIPDOffset},
		{"blackLevel", headsetConfig.blackLevel},
		{"colorMultiplier", {
			{"r", headsetConfig.colorMultiplier.r},
			{"g", headsetConfig.colorMultiplier.g},
			{"b", headsetConfig.colorMultiplier.b},
		}},
		{"distortionProfile", headsetConfig.distortionProfile},
		{"distortionZoom", headsetConfig.distortionZoom},
		{"fovZoom", headsetConfig.fovZoom},
		{"flatFovZoom", headsetConfig.flatFovZoom},
		{"subpixelShift", headsetConfig.subpixelShift},
		{"subpixelOffsets", headsetConfig.subpixelOffsets},
		{"resolutionX", headsetConfig.resolutionX},
		{"resolutionY", headsetConfig.resolutionY},
		{"displayRotation", headsetConfig.displayRotation},
		{"maxFovX", headsetConfig.maxFovX},
		{"maxFovY", headsetConfig.maxFovY},
		{"advancedFovLimits", headsetConfig.advancedFovLimits},
		{"maxFovOuter", headsetConfig.maxFovOuter},
		{"maxFovInner", headsetConfig.maxFovInner},
		{"maxFovTop", headsetConfig.maxFovTop},
		{"maxFovBottom", headsetConfig.maxFovBottom},
		{"distortionMeshResolution", headsetConfig.distortionMeshResolution},
		{"fovBurnInPrevention", headsetConfig.fovBurnInPrevention},
		{"fovClamping", headsetConfig.fovClamping},
		{"distortionProfileDeviceType", headsetConfig.distortionProfileDeviceType},
		{"renderResolutionMultiplierX", headsetConfig.renderResolutionMultiplierX},
		{"renderResolutionMultiplierY", headsetConfig.renderResolutionMultiplierY},
		{"superSamplingFilterPercent", headsetConfig.superSamplingFilterPercent},
		{"secondsFromVsyncToPhotons", headsetConfig.secondsFromVsyncToPhotons},
		{"secondsFromPhotonsToVblank", headsetConfig.secondsFromPhotonsToVblank},
		{"eyeRotation", headsetConfig.eyeRotation},
		{"autoEyeRotation", headsetConfig.autoEyeRotation},
		{"disableEye", headsetConfig.disableEye},
		{"disableEyeDecreaseFov", headsetConfig.disableEyeDecreaseFov},
		{"useViveBluetooth", headsetConfig.useViveBluetooth},
		{"directMode", headsetConfig.directMode},
		{"replaceIcons", headsetConfig.replaceIcons},
		{"edidVendorIdOverride", headsetConfig.edidVendorIdOverride},
		{"edidProductIdOverride", headsetConfig.edidProductIdOverride},
		{"dscVersion", headsetConfig.dscVersion},
		{"dscSliceCount", headsetConfig.dscSliceCount},
		{"dscBPPx16", headsetConfig.dscBPPx16},
		{"forceEnable", headsetConfig.forceEnable},
		{"parallelProjection", headsetConfig.parallelProjection},
		{"enableEyeTracking", headsetConfig.enableEyeTracking},
		{"proximitySensorType", (int)headsetConfig.proximitySensorType},
		{"hiddenArea", {
			{"enable", headsetConfig.hiddenArea.enable},
			{"testMode", headsetConfig.hiddenArea.testMode},
			{"detailLevel", headsetConfig.hiddenArea.detailLevel},
			{"radiusTopOuter", headsetConfig.hiddenArea.radiusTopOuter},
			{"radiusTopInner", headsetConfig.hiddenArea.radiusTopInner},
			{"radiusBottomInner", headsetConfig.hiddenArea.radiusBottomInner},
			{"radiusBottomOuter", headsetConfig.hiddenArea.radiusBottomOuter},
			{"autoHiddenArea", headsetConfig.hiddenArea.autoHiddenArea},
		}},
		{"stationaryDimming", {
			{"enable", headsetConfig.stationaryDimming.enable},
			{"movementThreshold", headsetConfig.stationaryDimming.movementThreshold},
			{"movementTime", headsetConfig.stationaryDimming.movementTime},
			{"dimBrightnessPercent", headsetConfig.stationaryDimming.dimBrightnessPercent},
			{"dimSeconds", headsetConfig.stationaryDimming.dimSeconds},
			{"brightenSeconds", headsetConfig.stationaryDimming.brightenSeconds},
		}},
	};
	// Handle Pimax-specific config via runtime type check
	if(Config::PimaxHeadsetConfig* pimaxConfig = dynamic_cast<Config::PimaxHeadsetConfig*>(&headsetConfig)){
		result["recenterPimaxPlayspace"] = pimaxConfig->recenterPimaxPlayspace;
		result["enablePimaxPassthrough"] = pimaxConfig->enablePimaxPassthrough;
		result["forcePimaxPassthrough"] = pimaxConfig->forcePimaxPassthrough;
		result["enablePimaxHandTracking"] = pimaxConfig->enablePimaxHandTracking;
		result["pimaxLegacyHandTrackingInput"] = pimaxConfig->pimaxLegacyHandTrackingInput;
	}
	return result;
}
void ConfigLoader::WriteInfo(){
	std::lock_guard<std::mutex> lock(infoWriteLock);
	info.needToWrite = false;
	std::string infoPath = GetConfigFolder() + "info.json";
	std::ofstream infoFile(infoPath);
	if(!infoFile.is_open()){
		#ifdef _WIN32
		DriverLog("Failed to open info.json for writing: %d", GetLastError());
		#else
		DriverLog("Failed to open info.json for writing");
		#endif
		return;
	}
	try{
		Config defaultSettings = {};
		std::map<std::string,int> emptyObject = {};
		ordered_json data = {
			{"about", "This file is not for configuration. It provides info from the driver for other utilities to use."},
			{"defaultSettings", {
				{"meganeX8K", baseHeadsetInfo(defaultSettings.meganeX8K)},
				{"dreamAir", baseHeadsetInfo(defaultSettings.dreamAir)},
				{"dreamAirSE", baseHeadsetInfo(defaultSettings.dreamAirSE)},
				{"crystalSuper50PPD", baseHeadsetInfo(defaultSettings.crystalSuper50PPD)},
				{"crystalSuper57PPD", baseHeadsetInfo(defaultSettings.crystalSuper57PPD)},
				{"crystalSuperUltrawide", baseHeadsetInfo(defaultSettings.crystalSuperUltrawide)},
				{"crystalSuperMicroOLED", baseHeadsetInfo(defaultSettings.crystalSuperMicroOLED)},
				{"crystalLight", baseHeadsetInfo(defaultSettings.crystalLight)},
				{"crystalOG", baseHeadsetInfo(defaultSettings.crystalOG)},
				{"pimax5KSuper", baseHeadsetInfo(defaultSettings.pimax5KSuper)},
				{"pimax5KPlus", baseHeadsetInfo(defaultSettings.pimax5KPlus)},
				{"pimax8KX", baseHeadsetInfo(defaultSettings.pimax8KX)},
				{"pimax8KPlus", baseHeadsetInfo(defaultSettings.pimax8KPlus)},
				{"pimaxArtisan", baseHeadsetInfo(defaultSettings.pimaxArtisan)},
				{"pimaxGeneric", baseHeadsetInfo(defaultSettings.pimaxGeneric)},
				{"generalHeadset", {
					{"useViveBluetooth", defaultSettings.generalHeadset.useViveBluetooth},
					{"lighthouseCalibrationDeviceOverride", defaultSettings.generalHeadset.lighthouseCalibrationDeviceOverride},
					{"renderResolutionMultiplierX", defaultSettings.generalHeadset.renderResolutionMultiplierX},
					{"renderResolutionMultiplierY", defaultSettings.generalHeadset.renderResolutionMultiplierY},
				}},
				{"customShader", {
					{"enable", defaultSettings.customShader.enable},
					{"enableForMeganeX8K", defaultSettings.customShader.enableForMeganeX8K},
					{"enableForPimax", defaultSettings.customShader.enableForPimax},
					{"enableForOther", defaultSettings.customShader.enableForOther},
					{"contrast", defaultSettings.customShader.contrast},
					{"contrastMidpoint", defaultSettings.customShader.contrastMidpoint},
					{"contrastLinear", defaultSettings.customShader.contrastLinear},
					{"contrastPerEye", defaultSettings.customShader.contrastPerEye},
					{"contrastPerEyeLinear", defaultSettings.customShader.contrastPerEyeLinear},
					{"contrastLeft", defaultSettings.customShader.contrastLeft},
					{"contrastMidpointLeft", defaultSettings.customShader.contrastMidpointLeft},
					{"contrastRight", defaultSettings.customShader.contrastRight},
					{"contrastMidpointRight", defaultSettings.customShader.contrastMidpointRight},
					{"saturation", defaultSettings.customShader.saturation},
					{"gamma", defaultSettings.customShader.gamma},
					{"subpixelShift", defaultSettings.customShader.subpixelShift},
					{"disableMuraCorrection", defaultSettings.customShader.disableMuraCorrection},
					{"disableBlackLevels", defaultSettings.customShader.disableBlackLevels},
					{"srgbColorCorrection", defaultSettings.customShader.srgbColorCorrection},
					{"srgbWhitePointCorrection", defaultSettings.customShader.srgbWhitePointCorrection},
					{"srgbColorCorrectionMatrix", defaultSettings.customShader.srgbColorCorrectionMatrix},
					{"lensColorCorrection", defaultSettings.customShader.lensColorCorrection},
					{"dither10Bit", defaultSettings.customShader.dither10Bit},
					{"enableFilterForOverlay", defaultSettings.customShader.enableFilterForOverlay},
					{"enableFilterForDashboard", defaultSettings.customShader.enableFilterForDashboard},
					{"samplingFilter", defaultSettings.customShader.samplingFilter},
					{"samplingFilterHorizontalPercent", defaultSettings.customShader.samplingFilterHorizontalPercent},
					{"samplingFilterVerticalPercent", defaultSettings.customShader.samplingFilterVerticalPercent},
					{"samplingFilterFXAA2SharpenStrength", defaultSettings.customShader.samplingFilterFXAA2SharpenStrength},
					{"samplingFilterFXAA2SharpenClamp", defaultSettings.customShader.samplingFilterFXAA2SharpenClamp},
					{"samplingFilterFXAA2CASStrength", defaultSettings.customShader.samplingFilterFXAA2CASStrength},
					{"samplingFilterFXAA2CASContrast", defaultSettings.customShader.samplingFilterFXAA2CASContrast},
					{"samplingFilterLumaSharpenStrength", defaultSettings.customShader.samplingFilterLumaSharpenStrength},
					{"samplingFilterLumaSharpenClamp", defaultSettings.customShader.samplingFilterLumaSharpenClamp},
					{"samplingFilterLumaSharpenPattern", defaultSettings.customShader.samplingFilterLumaSharpenPattern},
					{"samplingFilterLumaSharpenRadius", defaultSettings.customShader.samplingFilterLumaSharpenRadius},
					{"samplingFilterCASStrength", defaultSettings.customShader.samplingFilterCASStrength},
					{"samplingFilterCASContrast", defaultSettings.customShader.samplingFilterCASContrast},
					{"colorMultiplier", {
						{"r", defaultSettings.customShader.colorMultiplier.r},
						{"g", defaultSettings.customShader.colorMultiplier.g},
						{"b", defaultSettings.customShader.colorMultiplier.b},
					}},
					{"enablePackedFoveation", defaultSettings.customShader.enablePackedFoveation},
					{"packedFoveationDataThreshold", defaultSettings.customShader.packedFoveationDataThreshold},
					{"packedFoveationDisableForInvalidData", defaultSettings.customShader.packedFoveationDisableForInvalidData},
					{"packedFoveationFovX", defaultSettings.customShader.packedFoveationFovX},
					{"packedFoveationFovY", defaultSettings.customShader.packedFoveationFovY},
					{"packedFoveationCenterSizeX", defaultSettings.customShader.packedFoveationCenterSizeX},
					{"packedFoveationCenterSizeY", defaultSettings.customShader.packedFoveationCenterSizeY},
					{"packedFoveationCentered", defaultSettings.customShader.packedFoveationCentered},
					{"packedFoveationGridCount", defaultSettings.customShader.packedFoveationGridCount},
					{"packedFoveationCellPadding", defaultSettings.customShader.packedFoveationCellPadding},
					{"packedFoveationFoveaPadding", defaultSettings.customShader.packedFoveationFoveaPadding},
					{"packedFoveationFoveaTransition", defaultSettings.customShader.packedFoveationFoveaTransition},
					{"packedFoveationDataPixelSize", defaultSettings.customShader.packedFoveationDataPixelSize},
					{"softClipEnabled", defaultSettings.customShader.softClipEnabled},
					{"softClipPoint", defaultSettings.customShader.softClipPoint},
					{"softClipStrength", defaultSettings.customShader.softClipStrength},
				}},
				{"forceTracking", defaultSettings.forceTracking},
				{"forceTrackingHeadsetOnly", defaultSettings.forceTrackingHeadsetOnly},
				{"takeCompositorScreenshots", defaultSettings.takeCompositorScreenshots},
				{"enableRenderDocServerFrameCapture", defaultSettings.enableRenderDocServerFrameCapture},
				{"onlyHandlePrivateFunctionality", defaultSettings.onlyHandlePrivateFunctionality},
				// {"watchDistortionProfiles", defaultSettings.watchDistortionProfiles}
			}},
			{"builtInDistortionProfiles", emptyObject},
			{"resolution", {
				{"fovX", info.renderFovX},
				{"fovY", info.renderFovY},
				{"fovMaxX", info.renderFovMaxX},
				{"fovMaxY", info.renderFovMaxY},
				{"fovMaxOuter", info.renderFovMaxOuter},
				{"fovMaxInner", info.renderFovMaxInner},
				{"fovMaxTop", info.renderFovMaxTop},
				{"fovMaxBottom", info.renderFovMaxBottom},
				{"combinedFovX", info.combinedFovX},
				{"combinedFovY", info.combinedFovY},
				{"renderResolution1To1X", info.renderResolution1To1X},
				{"renderResolution1To1Y", info.renderResolution1To1Y},
				{"renderResolution1To1Percent", info.renderResolution1To1Percent},
				{"renderResolution100PercentX", info.renderResolution100PercentX},
				{"renderResolution100PercentY", info.renderResolution100PercentY},
				{"outputResolutionX", info.outputResolutionX},
				{"outputResolutionY", info.outputResolutionY},
			}},
			{"connectedHeadset", (int)info.connectedHeadset},
			{"nonNativeHeadsetFound", info.nonNativeHeadsetFound},
			{"isDashboardOpen", info.isDashboardOpen},
			{"debugLog", info.debugLog},
			{"driverName", info.driverName},
			{"driverResources", info.driverResources},
			{"steamvrResources", info.steamvrResources},
			{"steamvrRoot", info.steamvrRoot},
			{"driverVersion", driverVersion}
		};
		ordered_json& distortionProfilesJson = data["builtInDistortionProfiles"];
		for(auto profilePair : builtInDistortionProfiles){
			auto profile = profilePair.second;
			// Serialize as single string when there's only one device for backward compatibility
			ordered_json deviceJson;
			if(profile.device.size() == 1){
				deviceJson = profile.device[0];
			}else{
				deviceJson = profile.device;
			}
			ordered_json profileJson = {
				{"device", deviceJson},
				{"description", profile.description},
				{"author", profile.author},
				{"creationDate", profile.creationDate},
				{"type", profile.type},
			};
			if(profile.type == "RadialBezier"){
				profileJson["distortions"] = profile.distortions;
				profileJson["distortionsRed"] = profile.distortionsRed;
				profileJson["distortionsBlue"] = profile.distortionsBlue;
				profileJson["legacySmoothing"] = profile.legacySmoothing;
				profileJson["smoothAmount"] = profile.smoothAmount;
				profileJson["offsetX"] = profile.offsetX;
				profileJson["offsetY"] = profile.offsetY;
			}
			profileJson["eyeRotationOffset"] = profile.eyeRotationOffset;
			distortionProfilesJson[profile.name] = profileJson;
		}
		infoFile << data.dump(1, '\t');
	}catch(const std::exception& e){
		DriverLog("Failed to write info: %s", e.what());
	}
	infoFile.close();
	// wake the socket server event monitor so it sends the current state events to clients immediately
	configSocketServer.BroadcastStateEvents();
}

void ConfigLoader::ReadInfo(){
	std::string infoPath = GetConfigFolder() + "info.json";
	std::ifstream infoFile(infoPath);
	if(!infoFile.is_open()){
		#ifdef _WIN32
		DriverLog("Failed to open info.json for reading: %d", GetLastError());
		#else
		DriverLog("Failed to open info.json for reading");
		#endif
		return;
	}
	try{
		std::lock_guard<std::mutex> lock(driverConfigLock);
		json data = json::parse(infoFile, nullptr, true, true);
		if(data["driverName"].is_string()){
			info.driverName = data["driverName"].get<std::string>();
		}
		if(data["driverResources"].is_string()){
			info.driverResources = data["driverResources"].get<std::string>();
		}
		if(data["steamvrResources"].is_string()){
			info.steamvrResources = data["steamvrResources"].get<std::string>();
		}
		if(data["steamvrRoot"].is_string()){
			info.steamvrRoot = data["steamvrRoot"].get<std::string>();
		}
		if(data["connectedHeadset"].is_number()){
			info.connectedHeadset = (Config::HeadsetType)data["connectedHeadset"].get<int>();
		}
		if(data["resolution"].is_object()){
			auto res = data["resolution"];
			if(res["fovX"].is_number()) info.renderFovX = res["fovX"].get<double>();
			if(res["fovY"].is_number()) info.renderFovY = res["fovY"].get<double>();
			if(res["fovMaxX"].is_number()) info.renderFovMaxX = res["fovMaxX"].get<double>();
			if(res["fovMaxY"].is_number()) info.renderFovMaxY = res["fovMaxY"].get<double>();
			if(res["fovMaxOuter"].is_number()) info.renderFovMaxOuter = res["fovMaxOuter"].get<double>();
			if(res["fovMaxInner"].is_number()) info.renderFovMaxInner = res["fovMaxInner"].get<double>();
			if(res["fovMaxTop"].is_number()) info.renderFovMaxTop = res["fovMaxTop"].get<double>();
			if(res["fovMaxBottom"].is_number()) info.renderFovMaxBottom = res["fovMaxBottom"].get<double>();
			if(res["combinedFovX"].is_number()) info.combinedFovX = res["combinedFovX"].get<double>();
			if(res["combinedFovY"].is_number()) info.combinedFovY = res["combinedFovY"].get<double>();
			if(res["renderResolution1To1X"].is_number()) info.renderResolution1To1X = res["renderResolution1To1X"].get<int>();
			if(res["renderResolution1To1Y"].is_number()) info.renderResolution1To1Y = res["renderResolution1To1Y"].get<int>();
			if(res["renderResolution1To1Percent"].is_number()) info.renderResolution1To1Percent = res["renderResolution1To1Percent"].get<double>();
			if(res["renderResolution100PercentX"].is_number()) info.renderResolution100PercentX = res["renderResolution100PercentX"].get<int>();
			if(res["renderResolution100PercentY"].is_number()) info.renderResolution100PercentY = res["renderResolution100PercentY"].get<int>();
			if(res["outputResolutionX"].is_number()) info.outputResolutionX = res["outputResolutionX"].get<int>();
			if(res["outputResolutionY"].is_number()) info.outputResolutionY = res["outputResolutionY"].get<int>();
		}
		if(data["isDashboardOpen"].is_boolean()){
			info.isDashboardOpen = data["isDashboardOpen"].get<bool>();
		}
		info.hasBeenUpdated = true;
	}catch(const std::exception& e){
		DriverLog("Failed to parse info.json: %s", e.what());
		return;
	}
}

void ConfigLoader::WriteDiagnosticInfo(){
	std::lock_guard<std::mutex> lock(diagnosticWriteLock);
	std::string diagnosticPath = GetConfigFolder() + "diagnostic.json";
	std::ofstream diagnosticFile(diagnosticPath);
	if(!diagnosticFile.is_open()){
		#ifdef _WIN32
		DriverLog("Failed to open diagnostic.json for writing: %d", GetLastError());
		#else
		DriverLog("Failed to open diagnostic.json for writing");
		#endif
		return;
	}
	ordered_json data = {
		{"about", "This file provides diagnostic information from the driver, updated 4 times per second."},
		{"vrserverPID", diagnosticInfo.vrserverPID},
		{"eyeTracking", {
			{"valid", diagnosticInfo.eyeTrackingValid},
			{"left", {
				{"angleX", diagnosticInfo.leftAngleX},
				{"angleY", diagnosticInfo.leftAngleY},
			}},
			{"right", {
				{"angleX", diagnosticInfo.rightAngleX},
				{"angleY", diagnosticInfo.rightAngleY},
			}},
			{"focalPoint", {
				{"x", diagnosticInfo.focalPointX},
				{"y", diagnosticInfo.focalPointY},
				{"z", diagnosticInfo.focalPointZ},
			}},
		}},
	};
	diagnosticFile << data.dump(1, '\t');
	diagnosticFile.close();
}

void ConfigLoader::WriteDiagnosticInfoThread(){
	while(started){
		if(info.needToWrite){
			// also handle writing info asynchronously
			WriteInfo();
		}
		WriteDiagnosticInfo();
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
	}
}

// void ConfigLoader::WriteInfoThread(){
	// while(started){
	// 	WriteInfo();
	// 	std::this_thread::sleep_for(std::chrono::milliseconds(10000));
	// }
// }
#ifdef _WIN32
void ConfigLoader::WatcherThread(){
	// watch for changes in the config file directory
	std::string configPath = GetConfigFolder();
	HANDLE hDir = CreateFileA(configPath.c_str(), FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
	if(hDir == INVALID_HANDLE_VALUE){
		DriverLog("Failed to open config directory for watching: %d", GetLastError());
		return;
	}
	while(started){
		DWORD bytesReturned;
		char buffer[1024]{};
		FILE_NOTIFY_INFORMATION* pNotify;
		BOOL success = ReadDirectoryChangesW(hDir, buffer, sizeof(buffer), FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME, &bytesReturned, NULL, NULL);
		if(!success){
			DriverLog("Failed to read directory changes: %d", GetLastError());
			break;
		}
		pNotify = (FILE_NOTIFY_INFORMATION*)buffer;
		bool hasReloadedConfig = false;
		bool hasReloadedInfo = false;
		do{
			std::wstring fileName(pNotify->FileName, pNotify->FileNameLength / sizeof(wchar_t));
			if(!hasReloadedConfig && fileName == L"settings.json" && (pNotify->Action == FILE_ACTION_MODIFIED || pNotify->Action == FILE_ACTION_ADDED || pNotify->Action == FILE_ACTION_RENAMED_NEW_NAME)){
				DriverLog("Config file changed, reloading...");
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
				while(driverConfig.hasBeenUpdated){
					// wait for the last config update to be used before doing another one
					std::this_thread::sleep_for(std::chrono::milliseconds(10)); 
				}
				ParseConfig();
				hasReloadedConfig = true;
			}
			if(watchInfo && !hasReloadedInfo && fileName == L"info.json" && (pNotify->Action == FILE_ACTION_MODIFIED || pNotify->Action == FILE_ACTION_ADDED || pNotify->Action == FILE_ACTION_RENAMED_NEW_NAME)){
				DriverLog("Info file changed, reloading...");
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
				ReadInfo();
				hasReloadedInfo = true;
			}
			pNotify = (FILE_NOTIFY_INFORMATION*)((char*)pNotify + pNotify->NextEntryOffset);
		}while(pNotify->NextEntryOffset != 0);
		//DriverLog("Waiting for next change...");
		std::this_thread::sleep_for(std::chrono::milliseconds(40));
	}
}

void ConfigLoader::WatcherThreadDistortions(){
	std::string configPath = GetConfigFolder() + "Distortion/";
	HANDLE hDir = CreateFileA(configPath.c_str(), FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
	if(hDir == INVALID_HANDLE_VALUE){
		DriverLog("Failed to open distortion directory for watching: %d", GetLastError());
		return;
	}
	while(started){
		DWORD bytesReturned;
		char buffer[1024]{};
		FILE_NOTIFY_INFORMATION* pNotify;
		BOOL success = ReadDirectoryChangesW(hDir, buffer, sizeof(buffer), FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME, &bytesReturned, NULL, NULL);
		if(!success){
			DriverLog("Failed to read directory changes: %d", GetLastError());
			break;
		}
		pNotify = (FILE_NOTIFY_INFORMATION*)buffer;
		do{
			std::wstring fileName(pNotify->FileName, pNotify->FileNameLength / sizeof(wchar_t));
			if(fileName.size() >= 5 && fileName.substr(fileName.size() - 5) == L".json" && (pNotify->Action == FILE_ACTION_MODIFIED || pNotify->Action == FILE_ACTION_ADDED || pNotify->Action == FILE_ACTION_RENAMED_NEW_NAME)){
				DriverLog("Distortion profile changed, reloading...");
				std::this_thread::sleep_for(std::chrono::milliseconds(10));
				while(driverConfig.hasBeenUpdated){
					// wait for the last config update to be used before doing another one
					std::this_thread::sleep_for(std::chrono::milliseconds(10)); 
				}
				ParseConfig();
				break;
			}
			pNotify = (FILE_NOTIFY_INFORMATION*)((char*)pNotify + pNotify->NextEntryOffset);
		}while(pNotify->NextEntryOffset != 0);
		std::this_thread::sleep_for(std::chrono::milliseconds(40));
	}
}
#elif __linux__
// use the c inotify system to watch for changes to the config file
#include <sys/inotify.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

void ConfigLoader::WatcherThread(){
	std::string configPath = GetConfigFolder();
	int fd = inotify_init();
	if(fd == -1){
		DriverLog("Error initializing inotify\n");
		return;
	}
	int wd = inotify_add_watch(fd, configPath.c_str(), IN_MODIFY | IN_CREATE);
	if(wd == -1){
		DriverLog("Error adding inotify watch to config folder\n");
		return;
	}
	char buffer[sizeof(struct inotify_event) * 16];
	while(started){
		int length = read(fd, buffer, sizeof(buffer));
		if(length == -1){
			DriverLog("Error reading inotify events\n");
			break;
		}
		// process events
		int i = 0;
		
		bool hasReloadedConfig = false;
		bool hasReloadedInfo = false;
		while(i < length){
			struct inotify_event *event = (struct inotify_event *) &buffer[i];
			if(event->mask & IN_MODIFY || event->mask & IN_CREATE){
				if(event->len){
					std::string fileName = event->name;
					if(fileName == "settings.json" && !hasReloadedConfig){
						DriverLog("Config file changed, reloading...");
						std::this_thread::sleep_for(std::chrono::milliseconds(10));
						while(driverConfig.hasBeenUpdated){
							// wait for the last config update to be used before doing another one
							std::this_thread::sleep_for(std::chrono::milliseconds(10)); 
						}
						ParseConfig();
						hasReloadedConfig = true;
					}
					if(fileName == "info.json" && !hasReloadedInfo){
						DriverLog("Info file changed, reloading...");
						std::this_thread::sleep_for(std::chrono::milliseconds(10));
						ReadInfo();
						hasReloadedInfo = true;
					}
				}
			}
			i += sizeof(struct inotify_event) + event->len;
		}
	}
	inotify_rm_watch(fd, wd);
	close(fd);
}


void ConfigLoader::WatcherThreadDistortions(){
	std::string configPath = GetConfigFolder() + "Distortion/";
	int fd = inotify_init();
	if(fd == -1){
		DriverLog("Error initializing inotify\n");
		return;
	}
	int wd = inotify_add_watch(fd, configPath.c_str(), IN_MODIFY | IN_CREATE);
	if(wd == -1){
		DriverLog("Error adding inotify watch to distortion folder\n");
		return;
	}
	char buffer[sizeof(struct inotify_event) * 16];
	while(started){
		int length = read(fd, buffer, sizeof(buffer));
		if(length == -1){
			DriverLog("Error reading inotify events\n");
			break;
		}
		// process events
		int i = 0;
		while(i < length){
			struct inotify_event *event = (struct inotify_event *) &buffer[i];
			if(event->mask & IN_MODIFY || event->mask & IN_CREATE){
				if(event->len){
					std::string fileName = event->name;
					if(fileName.size() >= 5 && fileName.substr(fileName.size() - 5) == ".json"){
						DriverLog("Distortion profile changed, reloading...");
							std::this_thread::sleep_for(std::chrono::milliseconds(10));
							while(driverConfig.hasBeenUpdated){
								// wait for the last config update to be used before doing another one
								std::this_thread::sleep_for(std::chrono::milliseconds(10)); 
							}
						ParseConfig();
						break;
					}
				}
			}
			i += sizeof(struct inotify_event) + event->len;
		}
	}
	inotify_rm_watch(fd, wd);
	close(fd);
}
#endif

				
// only define settings that most users will change and are unlikely to have their default changed
// settings not defined here will easily be able to have their defaults changed in the future for everyone
std::string defaultConfig = R"({
	
})";


void ConfigLoader::CreateDirectories(){
	try{
		// create directory
		std::filesystem::create_directories(GetConfigFolder());
		
		// create default config if it doesn't exist
		std::string configPath = GetConfigFolder() + "settings.json";
		if(!std::filesystem::exists(configPath)){
			std::ofstream configFile(configPath);
			configFile << defaultConfig;
			configFile.close();
		}
	}catch(const std::exception& e){
		DriverLog("Failed to create settings.json %s", e.what());
	}
}

void ConfigLoader::Start(){
	if(started){
		return;
	}
	started = true;
	
	CreateDirectories();
	
	// load config for the first time
	ParseConfig();
	
	bool onlyHandlePrivateFunctionality = false;
	#ifdef HAS_PRIVATE
	onlyHandlePrivateFunctionality = driverConfig.onlyHandlePrivateFunctionality;
	#endif
	
	try{
		if(watchInfo || onlyHandlePrivateFunctionality){
			ReadInfo();
		}else{
			WriteInfo();
			// start info thread
			// std::thread infoThread(&ConfigLoader::WriteInfoThread, this);
			// infoThread.detach();
		}
	}catch(const std::exception& e){
		DriverLog("Failed to manage info.json: %s", e.what());
	}
	if(watchInfo){
		// connect to the config socket server as a client so that this process (e.g. the compositor) also receives and applies overrides
		StartOverrideClient();
	}
	if(!watchInfo && !onlyHandlePrivateFunctionality){
		// Set the current process ID
		#ifdef _WIN32
		diagnosticInfo.vrserverPID = (uint32_t)GetCurrentProcessId();
		#else
		diagnosticInfo.vrserverPID = (uint32_t)getpid();
		#endif
		try{
			// start diagnostic info thread
			std::thread diagnosticThread(&ConfigLoader::WriteDiagnosticInfoThread, this);
			diagnosticThread.detach();
		}catch(const std::exception& e){
			DriverLog("Failed to start diagnostic thread: %s", e.what());
		}
	}
	try{	
		// start watcher thread
		std::thread watcher(&ConfigLoader::WatcherThread, this);
		// detach the thread to run forever
		watcher.detach();
		
		// create distortion profiles directory and watch if configured
		std::filesystem::create_directories(GetConfigFolder() + "Distortion/");
		// if(driverConfig.watchDistortionProfiles){
		std::thread distortionWatcher(&ConfigLoader::WatcherThreadDistortions, this);
		distortionWatcher.detach();
		// }
	}catch(const std::exception& e){
		DriverLog("Failed to start config watcher: %s", e.what());
	}
}


void ConfigLoader::SetConfigOverride(std::string overrideId, std::string jsonOverride){
	json* parsed = nullptr;
	try{
		// parse with support for comments
		parsed = new json(json::parse(jsonOverride, nullptr, true, true));
	}catch(const std::exception& e){
		DriverLog("Failed to parse config override from %s: %s", overrideId.c_str(), e.what());
		delete parsed;
		return;
	}
	{
		std::lock_guard<std::mutex> lock(configOverridesLock);
		auto existing = configOverrides.find(overrideId);
		if(existing != configOverrides.end()){
			delete static_cast<json*>(existing->second);
		}
		configOverrides[overrideId] = parsed;
	}
	DriverLog("Config override set by %s", overrideId.c_str());
	ParseConfig();
	// notify clients that opted in to receive overrides that this override was added or replaced
	ordered_json eventJson = *parsed;
	eventJson["overrideId"] = overrideId;
	configSocketServer.BroadcastOverrideEvent("OverrideSet", eventJson.dump());
}

void ConfigLoader::RemoveConfigOverride(std::string overrideId){
	bool hadOverride = false;
	{
		std::lock_guard<std::mutex> lock(configOverridesLock);
		auto existing = configOverrides.find(overrideId);
		if(existing != configOverrides.end()){
			delete static_cast<json*>(existing->second);
			configOverrides.erase(existing);
			hadOverride = true;
		}
	}
	if(hadOverride){
		DriverLog("Config override removed from %s", overrideId.c_str());
		ParseConfig();
		// notify clients that opted in to receive overrides that this override was removed
		ordered_json eventJson = {{"overrideId", overrideId}};
		configSocketServer.BroadcastOverrideEvent("OverrideRemoved", eventJson.dump());
	}
}

// override client
// A single-threaded synchronous client that connects to the ConfigSocketServer and
// receives overrides via the ReceiveOverrides command. This lets a read-only process
// such as the compositor (which runs with watchInfo set) also apply overrides. It uses
// the simple synchronous I/O APIs because there is only one thread doing I/O, so the
// overlapped I/O that the server needs is not required here.
void ConfigLoader::StartOverrideClient(){
	if(overrideClientStarted){
		return;
	}
	overrideClientStarted = true;
	try{
		std::thread clientThread(&ConfigLoader::OverrideClientThread, this);
		clientThread.detach();
	}catch(const std::exception& e){
		DriverLog("Failed to start override client: %s", e.what());
	}
}

void ConfigLoader::OverrideClientThread(){
	overrideClientRunning = true;
	while(started && overrideClientRunning){
		// the open connection: a pipe handle on Windows, a socket fd on Linux.
		// stored as void* so the rest of the code uses a single variable name.
		void* connection = nullptr;
		#ifdef _WIN32
		for(int attempt = 0; attempt < 50 && (connection == nullptr || connection == INVALID_HANDLE_VALUE); attempt++){
			connection = (void*)CreateFileA("\\\\.\\pipe\\CustomHeadset", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
			if(connection == nullptr || connection == INVALID_HANDLE_VALUE){
				Sleep(1000);
			}
		}
		if(connection == nullptr || connection == INVALID_HANDLE_VALUE){
			DriverLog("Override client: could not connect to pipe");
			break;
		}
		#else
		char* runtimeDir = std::getenv("XDG_RUNTIME_DIR");
		std::string socketPath = (runtimeDir != nullptr && runtimeDir[0] != '\0' ? std::string(runtimeDir) : "/tmp") + "/CustomHeadset.sock";
		for(int attempt = 0; attempt < 50 && connection == nullptr; attempt++){
			int fd = socket(AF_UNIX, SOCK_STREAM, 0);
			if(fd == -1){
				break;
			}
			struct sockaddr_un addr = {};
			addr.sun_family = AF_UNIX;
			strncpy(addr.sun_path, socketPath.c_str(), sizeof(addr.sun_path) - 1);
			if(connect(fd, (struct sockaddr*)&addr, sizeof(addr)) == -1){
				close(fd);
				std::this_thread::sleep_for(std::chrono::milliseconds(1000));
			}else{
				connection = (void*)(intptr_t)fd;
			}
		}
		if(connection == nullptr){
			DriverLog("Override client: could not connect to socket %s", socketPath.c_str());
			break;
		}
		#endif
		DriverLog("Override client: connected to server");
		
		// synchronous read/write helpers (single thread, so no overlapped I/O needed).
		auto writeAll = [](void* connection, const char* buffer, size_t length) -> bool{
			size_t total = 0;
			while(total < length){
				#ifdef _WIN32
				DWORD chunk = 0;
				if(!WriteFile((HANDLE)connection, buffer + total, (DWORD)(length - total), &chunk, NULL) || chunk == 0) return false;
				#else
				ssize_t chunk = write((int)(intptr_t)connection, buffer + total, length - total);
				if(chunk <= 0) return false;
				#endif
				total += (size_t)chunk;
			}
			return true;
		};
		auto readAll = [](void* connection, char* buffer, size_t length) -> bool{
			size_t total = 0;
			while(total < length){
				#ifdef _WIN32
				DWORD chunk = 0;
				if(!ReadFile((HANDLE)connection, buffer + total, (DWORD)(length - total), &chunk, NULL) || chunk == 0) return false;
				#else
				ssize_t chunk = read((int)(intptr_t)connection, buffer + total, length - total);
				if(chunk <= 0) return false;
				#endif
				total += (size_t)chunk;
			}
			return true;
		};
		auto sendMessage = [&](const std::string& name, const std::string& data) -> bool{
			std::vector<char> buffer;
			buffer.reserve(1 + name.size() + 1 + 4 + data.size() + 1);
			buffer.push_back((char)(uint8_t)name.size());
			buffer.insert(buffer.end(), name.begin(), name.end());
			buffer.push_back(0);
			uint32_t dataSize = (uint32_t)data.size();
			buffer.push_back((char)(dataSize & 0xFF));
			buffer.push_back((char)((dataSize >> 8) & 0xFF));
			buffer.push_back((char)((dataSize >> 16) & 0xFF));
			buffer.push_back((char)((dataSize >> 24) & 0xFF));
			buffer.insert(buffer.end(), data.begin(), data.end());
			buffer.push_back(0);
			return writeAll(connection, buffer.data(), buffer.size());
		};
		
		// opt in to receiving overrides, the server immediately dumps all existing overrides
		if(!sendMessage("ReceiveOverrides", "")){
			DriverLog("Override client: failed to send ReceiveOverrides");
		}
		
		// read messages until the connection is lost
		while(started && overrideClientRunning){
			uint8_t nameSize = 0;
			if(!readAll(connection, (char*)&nameSize, 1) || nameSize == 0){
				break;
			}
			std::string name(nameSize, '\0');
			if(!readAll(connection, name.data(), nameSize)) break;
			char nameNull = 0;
			if(!readAll(connection, &nameNull, 1)) break;
			uint32_t dataSize = 0;
			if(!readAll(connection, (char*)&dataSize, 4)) break;
			std::string data;
			if(dataSize > 0){
				if(dataSize > 16 * 1024 * 1024) break;
				data.resize(dataSize);
				if(!readAll(connection, data.data(), dataSize)) break;
			}
			char dataNull = 0;
			if(!readAll(connection, &dataNull, 1)) break;
			
			if(name == "OverrideSet"){
				// apply the override, the overrideId field identifies which client it belongs to
				std::string overrideId = "unknown";
				std::string overrideData = data;
				try{
					ordered_json parsed = ordered_json::parse(data);
					if(parsed.contains("overrideId") && parsed["overrideId"].is_string()){
						overrideId = parsed["overrideId"].get<std::string>();
						// strip the routing field so it is not merged into the config
						parsed.erase("overrideId");
						overrideData = parsed.dump();
					}
				}catch(const std::exception& e){
					DriverLog("Override client: failed to parse OverrideSet event: %s", e.what());
					continue;
				}
				SetConfigOverride(overrideId, overrideData);
			}else if(name == "OverrideRemoved"){
				std::string overrideId = "unknown";
				try{
					ordered_json parsed = ordered_json::parse(data);
					if(parsed.contains("overrideId") && parsed["overrideId"].is_string()){
						overrideId = parsed["overrideId"].get<std::string>();
					}
				}catch(const std::exception& e){
					DriverLog("Override client: failed to parse OverrideRemoved event: %s", e.what());
					continue;
				}
				RemoveConfigOverride(overrideId);
			}
		}
		
		// connection lost, clean up and reconnect
		#ifdef _WIN32
		CloseHandle((HANDLE)connection);
		#else
		close((int)(intptr_t)connection);
		#endif
	}
}

ConfigLoader driverConfigLoader = {};