#include "BaseHeadset.h"
#include <chrono>
#include <cmath>
#include "../Distortion/RadialBezierDistortionProfile.h"
#include "../Config/Config.h"
#include "../Config/ConfigLoader.h"
#include "../HiddenArea/HiddenArea.h"
#include "../Helpers/DisplayHelper.h"

constexpr float kPi{ 3.1415926535897932384626433832795028841971693993751058209749445f };

void BaseHeadsetShim::PosTrackedDeviceActivate(uint32_t &unObjectId, vr::EVRInitError &returnValue){
	DriverLog("PosTrackedDeviceActivate");
	
	deviceIndex = unObjectId;

	// get property container
	vr::PropertyContainerHandle_t container = vr::VRProperties()->TrackedDeviceToPropertyContainer(unObjectId);
	
	std::string lighthouseName = vr::VRProperties()->GetStringProperty(container, vr::Prop_SerialNumber_String);
	std::string modelNumber = vr::VRProperties()->GetStringProperty(container, vr::Prop_ModelNumber_String);
	DriverLog("headset id: %s", lighthouseName.c_str());
	DriverLog("headset model: %s", modelNumber.c_str());
	if(!IsDesiredHeadset(modelNumber, container) && !GetConfig().forceEnable){
		// deactivate shim if this is not the correct headset
		shimActive = false;
		return;
	}
	shimDisplayComponent = true;
	driverConfigLoader.info.connectedHeadset = GetConfig().headsetType;
	
	isActive = true;
	
	if(GetConfig().displayName != ""){
		modelNumber = GetConfig().displayName;
		vr::VRProperties()->SetStringProperty(container, vr::Prop_ModelNumber_String, modelNumber.c_str());
	}

	// avoid "not fullscreen" warnings from vrmonitor
	vr::VRProperties()->SetBoolProperty( container, vr::Prop_IsOnDesktop_Bool, !GetConfig().directMode);
	vr::VRProperties()->SetBoolProperty( container, vr::Prop_DisplayDebugMode_Bool, GetConfig().directMode);
	
	
	// it blackscreens and immediately crashes windows when changed at runtime for the MeganeX on nvidia
	vr::VRProperties()->SetBoolProperty(container, vr::Prop_DisplaySupportsRuntimeFramerateChange_Bool, false);
	
	// vr::VRProperties()->SetFloatProperty(container, vr::Prop_DisplayFrequency_Float, 90.0f);
	
	// vr::VRProperties()->SetInt32Property(container, vr::Prop_EdidVendorID_Int32, 0xd222); // HVR htc vr
	// vr::VRProperties()->SetInt32Property(container, vr::Prop_EdidProductID_Int32, 43521); // vive
	
	// Prop_Hmd_SupportsHDR10_Bool does not actually make the connection to the headset 10 bit, however the compositor screenshots come out in 10 bit
	// vr::VRProperties()->SetBoolProperty(container, vr::Prop_Hmd_SupportsHDR10_Bool, true);
	// vr::VRProperties()->SetBoolProperty(container, vr::Prop_Hmd_SupportsHDCP14LegacyCompat_Bool, false);
	
	vr::EVRInputError proximityCreationResult = vr::VRDriverInput()->CreateBooleanComponent(container, "/proximity", &inputComponents[ComponentProximity]);
	if(proximityCreationResult || !inputComponents[ComponentProximity]){
		DriverLog("Create proximity input failed with error %i", proximityCreationResult);
	}else{
		DriverLog("Create proximity input success %i", inputComponents[ComponentProximity]);
	}
	
	if(GetConfig().replaceIcons){
		std::string folderName = "";
		switch(GetConfig().headsetType){
			case Config::HeadsetType::MeganeX8K:
				folderName = "meganex8k";
				break;
			case Config::HeadsetType::DreamAir:
			case Config::HeadsetType::DreamAirSE:
				folderName = "dreamair";
				break;
			case Config::HeadsetType::CrystalSuper50PPD:
			case Config::HeadsetType::CrystalSuper57PPD:
			case Config::HeadsetType::CrystalSuperUltrawide:
			case Config::HeadsetType::CrystalSuperMicroOLED:
			case Config::HeadsetType::CrystalLight:
			case Config::HeadsetType::CrystalOG:
			case Config::HeadsetType::Pimax5KSuper:
			case Config::HeadsetType::Pimax5KPlus:
			case Config::HeadsetType::Pimax8KX:
			case Config::HeadsetType::Pimax8KPlus:
			case Config::HeadsetType::PimaxArtisan:
			case Config::HeadsetType::PimaxGeneric:
				folderName = "crystal";
				break;
		}
		if(folderName != ""){
			// update icons
			std::string iconPath = "{" + driverConfigLoader.info.driverName + "}/icons/" + folderName;
			vr::VRProperties()->SetStringProperty(container, vr::Prop_NamedIconPathDeviceOff_String, (iconPath + "/headset_status_off.png").c_str());
			vr::VRProperties()->SetStringProperty(container, vr::Prop_NamedIconPathDeviceSearching_String, (iconPath + "/headset_status_searching.gif").c_str());
			vr::VRProperties()->SetStringProperty(container, vr::Prop_NamedIconPathDeviceSearchingAlert_String, (iconPath + "/headset_status_searching_alert.gif").c_str());
			vr::VRProperties()->SetStringProperty(container, vr::Prop_NamedIconPathDeviceReady_String, (iconPath + "/headset_status_ready.png").c_str());
			vr::VRProperties()->SetStringProperty(container, vr::Prop_NamedIconPathDeviceReadyAlert_String, (iconPath + "/headset_status_ready_alert.png").c_str());
			vr::VRProperties()->SetStringProperty(container, vr::Prop_NamedIconPathDeviceNotReady_String, (iconPath + "/headset_status_error.png").c_str());
			vr::VRProperties()->SetStringProperty(container, vr::Prop_NamedIconPathDeviceStandby_String, (iconPath + "/headset_status_standby.png").c_str());
			vr::VRProperties()->SetStringProperty(container, vr::Prop_NamedIconPathDeviceStandbyAlert_String, (iconPath + "/headset_status_standby_alert.png").c_str());
		}
	}	

	
	// set ipd
	// float ipd = vr::VRSettings()->GetFloat("driver_CustomHeadsetOpenVR", "ipd");
	// SetIPD(ipd / 1000.0);
	
	
	// vr::VRServerDriverHost()->SetRecommendedRenderTargetSize(unObjectId, 5000, 5000);
	distortionProfileConstructor.distortionSettings.resolution = (float)std::min(GetConfig().resolutionX, GetConfig().resolutionY);
	distortionProfileConstructor.distortionSettings.resolutionX = (float)GetConfig().resolutionX;
	distortionProfileConstructor.distortionSettings.resolutionY = (float)GetConfig().resolutionY;
	
	// initialize random value for session
	fovBurnInOffset = (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count() % 10000) / 10000.f * 3.f;
	DriverLog("fovBurnInOffset: %f", fovBurnInOffset);
	
	
	distortionProfileConstructor.distortionSettings.noneDistortionFovHorizontal = 95;
	distortionProfileConstructor.distortionSettings.noneDistortionFovVertical = 95;
	
	// start collection of the context so we can send events later
	deviceProvider->SendContextCollectionEvents(unObjectId);
	
	if(!testThread.joinable()){
		testThread = std::thread(&BaseHeadsetShim::TestThread, this);
	}
	
	UpdateSettings();
	
	// returnValue = vr::VRInitError_None;
	if(returnValue != vr::VRInitError_None){
		// nothing is going to work if the driver has failed, so disable the shim
		shimActive = false;
	}
	
	SubActivate(container);
	
	DriverLog("Starting headset %s with code %i", modelNumber.c_str(), returnValue);
}
void BaseHeadsetShim::PosTrackedDeviceDeactivate(){
	isActive = false;
	SubDeactivate();
	DriverLog("PosTrackedDeviceDeactivate");
}

// defines the fov of the input image
bool BaseHeadsetShim::PreDisplayComponentGetProjectionRaw(vr::EVREye &eEye, float *&pfLeft, float *&pfRight, float *&pfBottom, float *&pfTop){
	distortionProfileConstructor.profile->GetProjectionRaw(eEye, pfLeft, pfRight, pfBottom, pfTop);
	DriverLog("PreDisplayComponentGetProjectionRaw %f %f %f %f", *pfLeft, *pfRight, *pfBottom, *pfTop);
	if(eEye == vr::Eye_Left && GetConfig().disableEye & 1 && GetConfig().disableEyeDecreaseFov){
		*pfTop = *pfRight = 0.000001f;
		*pfBottom = *pfLeft = -*pfTop;
	}
	if(eEye == vr::Eye_Right && GetConfig().disableEye & 2 && GetConfig().disableEyeDecreaseFov){
		*pfTop = *pfRight = 0.000001f;
		*pfBottom = *pfLeft = -*pfTop;
	}	
	return false;
}

// run for each vertex of the distortion mesh and outputs the uv coordinates to sample for each color
bool BaseHeadsetShim::PreDisplayComponentComputeDistortion(vr::EVREye &eEye, float &fU, float &fV, vr::DistortionCoordinates_t &coordinates){
	
	int resolutionX = GetConfig().resolutionX;
	int resolutionY = GetConfig().resolutionY;
	if(resolutionX == 2544 && resolutionY == 2544){
		// The Seeya panels in the Dream Air SE and Beyond have 16 pixels removed in each dimension on one side in full res mode which causes the center of the image to be offset. This fixes it
		float offset = -8 / 2544.0f;
		fU += offset;
		fV += offset;
	}
	float redU = fU;
	float redV = fV;
	float greenU = fU;
	float greenV = fV;
	float blueU = fU;
	float blueV = fV;
	// apply sub pixel offsets for super sampling
	float subpixelOffsetMultiplier = (float)(GetConfig().subpixelShift);
	if(subpixelOffsetMultiplier > 0){
		auto subpixelOffsets = GetConfig().subpixelOffsets;
		if(subpixelOffsets.size() >= 6){
			redU += subpixelOffsets[0] * subpixelOffsetMultiplier;
			redV += subpixelOffsets[1] * subpixelOffsetMultiplier;
			greenU += subpixelOffsets[2] * subpixelOffsetMultiplier;
			greenV += subpixelOffsets[3] * subpixelOffsetMultiplier;
			blueU += subpixelOffsets[4] *subpixelOffsetMultiplier;
			blueV += subpixelOffsets[5] * subpixelOffsetMultiplier;
		}
	}
	
	float minResolution = (float)std::min(resolutionX, resolutionY);
	float distortionZoom = (float)GetConfig().distortionZoom;
	float displayRotation = (float)GetConfig().displayRotation;
	// change range to -1 to 1 for coverage of the minResolution square, apply rotation, and apply zoom
	auto transformUV = [&](float &u, float &v){
		u = (u - 0.5f) * 2.0f;
		v = (v - 0.5f) * 2.0f;
		if(displayRotation == 1 || displayRotation == 3){
			// swap u and v for 90 and 270 rotation
			if(eEye == vr::Eye_Left){
				float tmp = u;
				u = -v;
				v = tmp;
			}else{
				float tmp = u;
				u = v;
				v = -tmp;
			}
		}
		if(displayRotation == 2 || displayRotation == 3){
			u *= -1;
			v *= -1;
		}
		// change range to -1 to 1 for coverage of the minResolution square
		u *= resolutionX / minResolution;
		v *= resolutionY / minResolution;
		u /= distortionZoom;
		v /= distortionZoom;
	};
	transformUV(redU, redV);
	transformUV(greenU, greenV);
	transformUV(blueU, blueV);
	
	std::lock_guard<std::mutex> lock(distortionProfileLock);
	// apply distortion profile to each color channel
	Point2D distortionRed = distortionProfileConstructor.profile->ComputeDistortion(eEye, ColorChannelRed, redU, redV);
	Point2D distortionGreen = distortionProfileConstructor.profile->ComputeDistortion(eEye, ColorChannelGreen, greenU, greenV);
	Point2D distortionBlue = distortionProfileConstructor.profile->ComputeDistortion(eEye, ColorChannelBlue, blueU, blueV);
	
	if(eEye == vr::Eye_Left && GetConfig().disableEye & 1){
		// this will completely cull the render mesh
		distortionRed = distortionGreen = distortionBlue = {-1, -1};
	}
	if(eEye == vr::Eye_Right && GetConfig().disableEye & 2){
		distortionRed = distortionGreen = distortionBlue = {-1, -1};
	}
	
	coordinates.rfRed[0] = distortionRed.x;
	coordinates.rfRed[1] = distortionRed.y;
	coordinates.rfGreen[0] = distortionGreen.x;
	coordinates.rfGreen[1] = distortionGreen.y;
	coordinates.rfBlue[0] = distortionBlue.x;
	coordinates.rfBlue[1] = distortionBlue.y;
	// change range to 0 to 1
	coordinates.rfRed[0] = coordinates.rfRed[0] * 0.5f + 0.5f;
	coordinates.rfRed[1] = coordinates.rfRed[1] * 0.5f + 0.5f;
	coordinates.rfGreen[0] = coordinates.rfGreen[0] * 0.5f + 0.5f;
	coordinates.rfGreen[1] = coordinates.rfGreen[1] * 0.5f + 0.5f;
	coordinates.rfBlue[0] = coordinates.rfBlue[0] * 0.5f + 0.5f;
	coordinates.rfBlue[1] = coordinates.rfBlue[1] * 0.5f + 0.5f;
	return false;
}

bool BaseHeadsetShim::PreDisplayComponentIsDisplayOnDesktop(bool &returnValue){
	returnValue = true;
	return false;
};
bool BaseHeadsetShim::PreDisplayComponentIsDisplayRealDisplay(bool &returnValue){
	returnValue = !GetConfig().directMode;
	return false;
};

// defined the resolution of the display or the size of the window when on the desktop
bool BaseHeadsetShim::PreDisplayComponentGetWindowBounds(int32_t *&pnX, int32_t *&pnY, uint32_t *&pnWidth, uint32_t *&pnHeight){
	*pnX = 0;
	*pnY = 0;
	if(GetConfig().displayRotation == 1 || GetConfig().displayRotation == 3){
		// applies to direct mode as well
		*pnWidth = GetConfig().resolutionY * 2;
		*pnHeight = GetConfig().resolutionX;
	}else{
		// applies to direct mode as well
		*pnWidth = GetConfig().resolutionX * 2;
		*pnHeight = GetConfig().resolutionY;
	}
	if(!GetConfig().directMode){
		int edidVendorId = GetConfig().edidVendorId;
		if(GetConfig().edidVendorIdOverride){
			edidVendorId = GetConfig().edidVendorIdOverride;
		}
		int edidProductId = GetConfig().edidProductId;
		if(GetConfig().edidProductIdOverride){
			edidProductId = GetConfig().edidProductIdOverride;
		}
		FindDisplayPosition(*pnWidth, *pnHeight, edidVendorId, edidProductId, pnX, pnY);
	}
	DriverLog("Display bounds: %i %i %i %i", *pnX, *pnY, *pnWidth, *pnHeight);
	return false;
}

// define where each eye is drawn onto the output screen
bool BaseHeadsetShim::PreDisplayComponentGetEyeOutputViewport(vr::EVREye &eEye, uint32_t *&pnX, uint32_t *&pnY, uint32_t *&pnWidth, uint32_t *&pnHeight){
	// X and Y from the config are seemingly reversed here because the panels are rotated 90 degrees
	if(GetConfig().displayRotation == 1 || GetConfig().displayRotation == 3){
		if(eEye == vr::Eye_Left){
			*pnX = 0;
			*pnY = 0;
			*pnWidth = GetConfig().resolutionY;
			*pnHeight = GetConfig().resolutionX;
		}else{
			*pnX = GetConfig().resolutionY;
			*pnY = 0;
			*pnWidth = GetConfig().resolutionY;
			*pnHeight = GetConfig().resolutionX;
		}
	}else{
		if(eEye == vr::Eye_Left){
			*pnX = 0;
			*pnY = 0;
			*pnWidth = GetConfig().resolutionX;
			*pnHeight = GetConfig().resolutionY;
		}else{
			*pnX = GetConfig().resolutionX;
			*pnY = 0;
			*pnWidth = GetConfig().resolutionX;
			*pnHeight = GetConfig().resolutionY;
		}
	}
	driverConfigLoader.info.outputResolutionX = *pnWidth;
	driverConfigLoader.info.outputResolutionY = *pnHeight;
	driverConfigLoader.WriteInfo();
	// if(eEye == vr::Eye_Left){
	// 	*pnX = 0;
	// 	*pnY = (5328 - 2880) / 2;;
	// 	*pnWidth = 2880;
	// 	*pnHeight = 2880;
	// }else{
	// 	*pnX = 2880;
	// 	*pnY = (5328 - 2880) / 2;;
	// 	*pnWidth = 2880;
	// 	*pnHeight = 2880;
	// }
	DriverLog("Eye output viewport bounds: %i %i %i %i %i", eEye, *pnX, *pnY, *pnWidth, *pnHeight);
	return false;
};

void BaseHeadsetShim::GetRecommendedRenderTargetSize(uint32_t* renderWidth, uint32_t* renderHeight){
	distortionProfileConstructor.GetRecommendedRenderTargetSize(renderWidth, renderHeight);
	*renderWidth  = static_cast<uint32_t>(*renderWidth  * GetConfig().renderResolutionMultiplierX);
	*renderHeight = static_cast<uint32_t>(*renderHeight * GetConfig().renderResolutionMultiplierY);
	// save to info
	float projectionLeft, projectionRight, projectionTop, projectionBottom;
	distortionProfileConstructor.profile->GetProjectionRaw(vr::Eye_Left, &projectionLeft, &projectionRight, &projectionBottom, &projectionTop);
	double fovX = (std::atan(projectionRight) - std::atan(projectionLeft)) * 180.0 / kPi;
	double fovY = (std::atan(projectionTop) - std::atan(projectionBottom)) * 180.0 / kPi;
	driverConfigLoader.info.renderFovX = fovX;
	driverConfigLoader.info.renderFovY = fovY;
	driverConfigLoader.info.renderResolution100PercentX = *renderWidth;
	driverConfigLoader.info.renderResolution100PercentY = *renderHeight;
	distortionProfileConstructor.profile->GetRecommendedRenderTargetSize(&driverConfigLoader.info.renderResolution1To1X, &driverConfigLoader.info.renderResolution1To1Y);
	double requiredPercentX = (double)(driverConfigLoader.info.renderResolution1To1X * driverConfigLoader.info.renderResolution1To1X) / 
		(double)(driverConfigLoader.info.renderResolution100PercentX * driverConfigLoader.info.renderResolution100PercentX);
	double requiredPercentY = (double)(driverConfigLoader.info.renderResolution1To1Y * driverConfigLoader.info.renderResolution1To1Y) / 
		(double)(driverConfigLoader.info.renderResolution100PercentY * driverConfigLoader.info.renderResolution100PercentY);
	double requiredPercent = std::max(requiredPercentX, requiredPercentY);
	driverConfigLoader.info.renderResolution1To1Percent = requiredPercent * 100.0;
	driverConfigLoader.info.needToWrite = true;
	
	// write advanced super sampling resolution, this won't apply until the game is relaunched
	vr::PropertyContainerHandle_t container = vr::VRProperties()->TrackedDeviceToPropertyContainer(0);
	vr::VRProperties()->SetInt32Property(container, vr::Prop_Hmd_MaxDistortedTextureWidth_Int32, (int)(driverConfigLoader.info.renderResolution1To1X * std::sqrt(GetConfig().superSamplingFilterPercent / 100.0)));
	vr::VRProperties()->SetInt32Property(container, vr::Prop_Hmd_MaxDistortedTextureHeight_Int32, (int)(driverConfigLoader.info.renderResolution1To1Y * std::sqrt(GetConfig().superSamplingFilterPercent / 100.0)));
}

// this is the 100% resolution in steamvr settings
bool BaseHeadsetShim::PreDisplayComponentGetRecommendedRenderTargetSize(uint32_t* &pnWidth, uint32_t* &pnHeight){
	GetRecommendedRenderTargetSize(pnWidth, pnHeight);
	return false;
}

// set ipd and adjust eye to head transform accordingly. ipd is in meters. angle it in radians
void BaseHeadsetShim::SetIPD(float ipd, float angle, float horizontalOffset){
	vr::PropertyContainerHandle_t container = vr::VRProperties()->TrackedDeviceToPropertyContainer(0);
	vr::VRProperties()->SetFloatProperty(container, vr::Prop_UserIpdMeters_Float, ipd);
	float c = std::cos(angle);
	float s = std::sin(angle);
	vr::HmdMatrix34_t leftEye = {{
		{ c, 0, s, -ipd / 2.0f + horizontalOffset},
		{ 0, 1, 0, 0},
		{-s, 0, c, 0},
	}};
	vr::HmdMatrix34_t rightEye = {{
		{c, 0, -s, ipd / 2.0f + horizontalOffset},
		{0, 1,  0, 0},
		{s, 0,  c, 0},
	}};
	vr::VRServerDriverHost()->SetDisplayEyeToHead(0, leftEye, rightEye);
}

void BaseHeadsetShim::SetProximity(bool inProximity, double now){
	if(now == 0){
		now = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
	}
	if(lastProximityValue != inProximity || std::abs(now - lastProximityTime) > 0.5){
		vr::VRDriverInput()->UpdateBooleanComponent(inputComponents[ComponentProximity], inProximity, 0);
		lastProximityValue = inProximity;
	}
	lastProximityTime = now;
}


void BaseHeadsetShim::RunFrame(){
	if(!isActive){
		// don't do anything if not the active device
		return;
	}
	double now = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
	double frameTime = now - lastFrameTime;
	if(lastFrameTime == 0){
		lastFrameTime = now;
		frameTime = 0;
	}
	static int debugFrameCount = 0;
	debugFrameCount++;
	if(frameTime >= 1.0 / 200.0){
		// only run a maximum of 200 times a second
		
		vr::PropertyContainerHandle_t container = vr::VRProperties()->TrackedDeviceToPropertyContainer(0);
	
		if(GetConfig().stationaryDimming.enable){
			vr::TrackedDevicePose_t hmdPos;
			vr::VRServerDriverHost()->GetRawTrackedDevicePoses(0, &hmdPos, 1);
			vr::HmdMatrix34_t rotation = hmdPos.mDeviceToAbsoluteTracking;
			// calculate angle between last and current rotation acos((trace(A'*B)-1)/2)*360/2/pi
			double angle = std::acos((rotation.m[0][0] * lastMovementRotation.m[0][0] + rotation.m[1][0] * lastMovementRotation.m[1][0] + rotation.m[2][0] * lastMovementRotation.m[2][0] +
				rotation.m[0][1] * lastMovementRotation.m[0][1] + rotation.m[1][1] * lastMovementRotation.m[1][1] + rotation.m[2][1] * lastMovementRotation.m[2][1] +
				rotation.m[0][2] * lastMovementRotation.m[0][2] + rotation.m[1][2] * lastMovementRotation.m[1][2] + rotation.m[2][2] * lastMovementRotation.m[2][2] - 1) / 2.0) * 360.0 / 2.0 / kPi;
			if(angle > GetConfig().stationaryDimming.movementThreshold){
				// moved past threshold
				// DriverLog("angle: %f", angle);
				lastMovementRotation = rotation;
				lastMovementTime = now;
			}
			double minBrightness = GetConfig().stationaryDimming.dimBrightnessPercent / 100.0;
			double dimmingAmount = 1 - minBrightness;
			if(lastMovementTime > now - GetConfig().stationaryDimming.movementTime){
				// still moving
				dimmingMultiplier += dimmingAmount / GetConfig().stationaryDimming.brightenSeconds * frameTime;
			}else{
				// stationary
				dimmingMultiplier -= dimmingAmount / GetConfig().stationaryDimming.dimSeconds * frameTime;
			}
			dimmingMultiplier = std::max(minBrightness, std::min(1.0, dimmingMultiplier));
			if(GetConfig().proximitySensorType == Config::ProximitySensorType::ProximitySensorTypeStationaryDimming && inputComponents[ComponentProximity]){
				SetProximity(dimmingMultiplier > minBrightness || now - lastMovementTime < 1, now);
			}
		}else{
			dimmingMultiplier = 1;
		}
		
		ConfigColor color = GetConfig().colorMultiplier;
		double brightness = 1;
		// brightness *= std::sin(now) * 0.5 + 0.5;
		brightness *= dimmingMultiplier;
		color.r *= brightness;
		color.g *= brightness;
		color.b *= brightness;
		if(lastColorMultiplier.r != color.r || lastColorMultiplier.g != color.g || lastColorMultiplier.b != color.b){
			lastColorMultiplier = color;
			vr::VRProperties()->SetVec3Property(container, vr::Prop_DisplayColorMultLeft_Vector3, {(float)color.r, (float)color.g, (float)color.b});
			vr::VRProperties()->SetVec3Property(container, vr::Prop_DisplayColorMultRight_Vector3, {(float)color.r, (float)color.g, (float)color.b});
		}
		
		if(GetConfig().proximitySensorType == Config::ProximitySensorType::ProximitySensorTypeAlwaysOn && inputComponents[ComponentProximity]){
			SetProximity(true, now);
		}
		if(GetConfig().proximitySensorType == Config::ProximitySensorType::ProximitySensorTypeAlwaysOff && inputComponents[ComponentProximity]){
			SetProximity(false, now);
		}
		
		bool isProximitySensorEnabled = std::abs(now - lastProximityTime) < 5 && GetConfig().proximitySensorType != Config::ProximitySensorType::ProximitySensorTypeNone;
		if(lastProximityEnabled != isProximitySensorEnabled){
			vr::VRProperties()->SetBoolProperty(container, vr::Prop_ContainsProximitySensor_Bool, isProximitySensorEnabled);
			lastProximityEnabled = isProximitySensorEnabled;
		}
		
		lastFrameTime = now;
	}
	
	if(driverConfig.hasBeenUpdated || ((now - lastDistortionChangeTime) > 0.5 && needsDistortionFinalization)){
		UpdateSettings();
	}
	
	SubRunFrame();
}

void BaseHeadsetShim::UpdateSettings(){
	double now = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
	
	vr::PropertyContainerHandle_t container = vr::VRProperties()->TrackedDeviceToPropertyContainer(0);
	

	vr::VRProperties()->SetFloatProperty(container, vr::Prop_DisplayGCBlackClamp_Float, (float)GetConfig().blackLevel);
	vr::VRProperties()->SetFloatProperty(container, vr::Prop_SecondsFromVsyncToPhotons_Float, (float)GetConfig().secondsFromVsyncToPhotons);
	vr::VRProperties()->SetFloatProperty(container, vr::Prop_SecondsFromPhotonsToVblank_Float, (float)GetConfig().secondsFromPhotonsToVblank);
	
	#define Prop_DSCVersion_Int32 (vr::ETrackedDeviceProperty)2110
	#define Prop_DSCSliceCount_Int32 (vr::ETrackedDeviceProperty)2111
	#define Prop_DSCBPPx16_Int32 (vr::ETrackedDeviceProperty)2112
	if(GetConfig().dscVersion == -1){
		vr::VRProperties()->EraseProperty(container, Prop_DSCVersion_Int32);
	}else{
		vr::VRProperties()->SetInt32Property(container, Prop_DSCVersion_Int32, GetConfig().dscVersion);
	}
	if(GetConfig().dscSliceCount == -1){
		vr::VRProperties()->EraseProperty(container, Prop_DSCSliceCount_Int32);
	}else{
		vr::VRProperties()->SetInt32Property(container, Prop_DSCSliceCount_Int32, GetConfig().dscSliceCount);
	}
	if(GetConfig().dscBPPx16 == -1){
		vr::VRProperties()->EraseProperty(container, Prop_DSCBPPx16_Int32);
	}else{
		vr::VRProperties()->SetInt32Property(container, Prop_DSCBPPx16_Int32, GetConfig().dscBPPx16);
	}
	if(GetConfig().edidVendorIdOverride != 0 && GetConfig().directMode){
		vr::VRProperties()->SetInt32Property(container, vr::Prop_EdidVendorID_Int32, GetConfig().edidVendorIdOverride);
	}else if(GetConfig().edidVendorId != 0 && GetConfig().directMode){
		vr::VRProperties()->SetInt32Property(container, vr::Prop_EdidVendorID_Int32, GetConfig().edidVendorId);
	}else{
		vr::VRProperties()->EraseProperty(container, vr::Prop_EdidVendorID_Int32);
	}
	if(GetConfig().edidProductIdOverride != 0 && GetConfig().directMode){
		vr::VRProperties()->SetInt32Property(container, vr::Prop_EdidProductID_Int32, GetConfig().edidProductIdOverride);
	}else if(GetConfig().edidProductId != 0 && GetConfig().directMode){
		vr::VRProperties()->SetInt32Property(container, vr::Prop_EdidProductID_Int32, GetConfig().edidProductId);
	}else{
		vr::VRProperties()->EraseProperty(container, vr::Prop_EdidProductID_Int32);
	}
	// DriverLog("edid vendor %i", vr::VRProperties()->GetInt32Property(container, vr::Prop_EdidVendorID_Int32));
	
	//bluetoothDevice
	if(GetConfig().useViveBluetooth){
		vr::VRProperties()->SetUint64Property(container, vr::Prop_AdditionalRadioFeatures_Uint64, vr::AdditionalRadioFeatures_HTCLinkBox);
	}

	// Set parallel projection property
	vr::VRProperties()->SetBoolProperty(container, vr::Prop_Hmd_EnableParallelRenderCameras_Bool, GetConfig().parallelProjection);

	if (GetConfig().hiddenArea != GetConfigOld().hiddenArea || GetConfigOld().disableEye != GetConfig().disableEye) { // This generally requires that you restart your game for it to update
		const auto& haConf = GetConfig().hiddenArea;
		if (!haConf.enable) {
			for (auto meshType : { vr::k_eHiddenAreaMesh_Standard, vr::k_eHiddenAreaMesh_Inverse, vr::k_eHiddenAreaMesh_LineLoop }) {
				vr::VRHiddenArea()->SetHiddenArea(vr::Eye_Left, meshType, nullptr, 0);
				vr::VRHiddenArea()->SetHiddenArea(vr::Eye_Right, meshType, nullptr, 0);
			}
		}
		else {
			// The compositor uses the LineLoop/Inverse mesh (depending on which is available),
			// but I haven't been able to set those without causing issues for the compositor at boot.
			// So for now we just set the Standard mesh that games seem to use (it's the one that matters for performance).
			if (haConf.enable && !haConf.autoHiddenArea) {
				for (auto meshType : { vr::k_eHiddenAreaMesh_Standard }) {
					for (auto eye : { vr::Eye_Left, vr::Eye_Right }) {
						auto mesh = HiddenArea::CreateHiddenAreaMesh(eye, meshType, haConf);
						auto err = vr::VRHiddenArea()->SetHiddenArea(eye, meshType, mesh.data(), (uint32_t)mesh.size());
						if (err != vr::TrackedProp_Success) {
							DriverLog("Failed to setHiddenArea type %d with error %d", static_cast<int>(meshType), err);
						}
					}
				}
				for (auto meshType : { vr::k_eHiddenAreaMesh_Inverse, vr::k_eHiddenAreaMesh_LineLoop }) {
					vr::VRHiddenArea()->SetHiddenArea(vr::Eye_Left, meshType, nullptr, 0);
					vr::VRHiddenArea()->SetHiddenArea(vr::Eye_Right, meshType, nullptr, 0);
				}
			}
		}
		if(GetConfig().disableEye & 1){
			vr::HmdVector2_t coverMesh[] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}}; // cover the whole screen
			vr::VRHiddenArea()->SetHiddenArea(vr::Eye_Left, vr::k_eHiddenAreaMesh_Standard, coverMesh, 6);
		}
		if(GetConfig().disableEye & 2){
			vr::HmdVector2_t coverMesh[] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}}; // cover the whole screen
			vr::VRHiddenArea()->SetHiddenArea(vr::Eye_Right, vr::k_eHiddenAreaMesh_Standard, coverMesh, 6);
		}
	}

	
	distortionProfileConstructor.distortionSettings.maxFovX = (float)GetConfig().maxFovX;
	distortionProfileConstructor.distortionSettings.maxFovY = (float)GetConfig().maxFovY;
	distortionProfileConstructor.distortionSettings.fovZoom = (float)GetConfig().fovZoom;
	distortionProfileConstructor.distortionSettings.flatFovZoom = (float)GetConfig().flatFovZoom;
	distortionProfileConstructor.distortionSettings.fovClamping = GetConfig().fovClamping;
	// the distortion profile applies either the total limits or the per-edge limits, see advancedFovLimits
	distortionProfileConstructor.distortionSettings.advancedFovLimits = GetConfig().advancedFovLimits;
	distortionProfileConstructor.distortionSettings.maxFovOuter = (float)GetConfig().maxFovOuter;
	distortionProfileConstructor.distortionSettings.maxFovInner = (float)GetConfig().maxFovInner;
	distortionProfileConstructor.distortionSettings.maxFovTop = (float)GetConfig().maxFovTop;
	distortionProfileConstructor.distortionSettings.maxFovBottom = (float)GetConfig().maxFovBottom;
	if(GetConfig().fovBurnInPrevention){
		float fovBurnInOffsetX = std::max(std::min((float)driverConfigLoader.info.renderFovMaxX - (float)GetConfig().maxFovX, fovBurnInOffset), 0.0f);
		float fovBurnInOffsetY = std::max(std::min((float)driverConfigLoader.info.renderFovMaxY - (float)GetConfig().maxFovY, fovBurnInOffset), 0.0f);
		distortionProfileConstructor.distortionSettings.maxFovX += fovBurnInOffsetX;
		distortionProfileConstructor.distortionSettings.maxFovY += fovBurnInOffsetY;
		// each edge covers about half of the total fov, so it gets half of the random offset
		auto edgeBurnInOffset = [&](double maxPossible, double limit){
			return std::max(std::min((float)maxPossible - (float)limit, fovBurnInOffset / 2.0f), 0.0f);
		};
		distortionProfileConstructor.distortionSettings.maxFovOuter += edgeBurnInOffset(driverConfigLoader.info.renderFovMaxOuter, GetConfig().maxFovOuter);
		distortionProfileConstructor.distortionSettings.maxFovInner += edgeBurnInOffset(driverConfigLoader.info.renderFovMaxInner, GetConfig().maxFovInner);
		distortionProfileConstructor.distortionSettings.maxFovTop += edgeBurnInOffset(driverConfigLoader.info.renderFovMaxTop, GetConfig().maxFovTop);
		distortionProfileConstructor.distortionSettings.maxFovBottom += edgeBurnInOffset(driverConfigLoader.info.renderFovMaxBottom, GetConfig().maxFovBottom);
	}
	
	
	bool shouldReInitializeDistortion = false;
	shouldReInitializeDistortion |= GetConfigOld().advancedFovLimits != GetConfig().advancedFovLimits;
	shouldReInitializeDistortion |= GetConfigOld().maxFovX != GetConfig().maxFovX;
	shouldReInitializeDistortion |= GetConfigOld().maxFovY != GetConfig().maxFovY;
	shouldReInitializeDistortion |= GetConfigOld().maxFovOuter != GetConfig().maxFovOuter;
	shouldReInitializeDistortion |= GetConfigOld().maxFovInner != GetConfig().maxFovInner;
	shouldReInitializeDistortion |= GetConfigOld().maxFovTop != GetConfig().maxFovTop;
	shouldReInitializeDistortion |= GetConfigOld().maxFovBottom != GetConfig().maxFovBottom;
	shouldReInitializeDistortion |= GetConfigOld().fovZoom != GetConfig().fovZoom;
	shouldReInitializeDistortion |= GetConfigOld().flatFovZoom != GetConfig().flatFovZoom;
	shouldReInitializeDistortion |= GetConfigOld().renderResolutionMultiplierX != GetConfig().renderResolutionMultiplierX;
	shouldReInitializeDistortion |= GetConfigOld().renderResolutionMultiplierY != GetConfig().renderResolutionMultiplierY;
	shouldReInitializeDistortion |= GetConfigOld().fovBurnInPrevention != GetConfig().fovBurnInPrevention;
	shouldReInitializeDistortion |= GetConfigOld().fovClamping != GetConfig().fovClamping;
	shouldReInitializeDistortion = shouldReInitializeDistortion && driverConfig.hasBeenUpdated;
	
	std::lock_guard<std::mutex> lock(distortionProfileLock);
	bool loadedNewDistortionProfile = distortionProfileConstructor.LoadDistortionProfile(GetConfig().distortionProfile);
	bool shouldUpdateDistortion = loadedNewDistortionProfile || shouldReInitializeDistortion;
	shouldUpdateDistortion |= GetConfigOld().distortionZoom != GetConfig().distortionZoom;
	shouldUpdateDistortion |= GetConfigOld().subpixelShift != GetConfig().subpixelShift;
	shouldUpdateDistortion |= GetConfigOld().subpixelOffsets != GetConfig().subpixelOffsets;
	shouldUpdateDistortion |= GetConfigOld().distortionMeshResolution != GetConfig().distortionMeshResolution;
	shouldUpdateDistortion |= GetConfigOld().disableEye != GetConfig().disableEye;
	shouldUpdateDistortion |= GetConfigOld().disableEyeDecreaseFov != GetConfig().disableEyeDecreaseFov;
	shouldUpdateDistortion |= GetConfigOld().displayRotation != GetConfig().displayRotation;
	shouldUpdateDistortion |= GetConfigOld().parallelProjection != GetConfig().parallelProjection;
	shouldUpdateDistortion |= GetConfig().parallelProjection && (GetConfigOld().eyeRotation != GetConfig().eyeRotation);
	shouldUpdateDistortion |= (now - lastDistortionChangeTime) > 0.5 && needsDistortionFinalization;
	
	bool delayedDistortionUpdate = false;
	delayedDistortionUpdate |= GetConfigOld().parallelProjection != GetConfig().parallelProjection;
	delayedDistortionUpdate = delayedDistortionUpdate && driverConfig.hasBeenUpdated;
	
	vr::VRProperties()->SetInt32Property(container, vr::Prop_DistortionMeshResolution_Int32, std::min(1024, GetConfig().distortionMeshResolution));
	if(GetConfigOld().superSamplingFilterPercent != GetConfig().superSamplingFilterPercent){
		uint32_t renderResolutionX, renderResolutionY;
		GetRecommendedRenderTargetSize(&renderResolutionX, &renderResolutionY);
	}
	
	if(shouldReInitializeDistortion && !loadedNewDistortionProfile){
		distortionProfileConstructor.ReInitializeProfile();
	}
	if(shouldUpdateDistortion){
		// mark to finalize if regenerating within 0.5 seconds of the last
		needsDistortionFinalization = (now - lastDistortionChangeTime < 0.5) || (delayedDistortionUpdate && driverConfig.hasBeenUpdated);
		lastDistortionChangeTime = now;
		if(needsDistortionFinalization){
			// it has changed so signal the compositor to regenerate the distortion mesh
			deviceProvider->SendVendorEvent(0, vr::VREvent_LensDistortionChanged, {}, 0);
			DriverLog("Sending distortion update");
		}
		// also update fov
		float leftEyeLeft, leftEyeRight, leftEyeTop, leftEyeBottom;
		distortionProfileConstructor.profile->GetProjectionRaw(vr::Eye_Left, &leftEyeLeft, &leftEyeRight, &leftEyeBottom, &leftEyeTop);
		float rightEyeLeft, rightEyeRight, rightEyeTop, rightEyeBottom;
		distortionProfileConstructor.profile->GetProjectionRaw(vr::Eye_Right, &rightEyeLeft, &rightEyeRight, &rightEyeBottom, &rightEyeTop);
		if(GetConfig().disableEye & 1 && GetConfig().disableEyeDecreaseFov){
			leftEyeRight = leftEyeTop = 0.000001f;
			leftEyeBottom = leftEyeLeft = -leftEyeTop;
		}
		if(GetConfig().disableEye & 2 && GetConfig().disableEyeDecreaseFov){
			rightEyeLeft = rightEyeTop = 0.000001f;
			rightEyeBottom = rightEyeRight = -rightEyeTop;
		}
		vr::VRServerDriverHost()->SetDisplayProjectionRaw(0, vr::HmdRect2_t{{leftEyeLeft, leftEyeBottom}, {leftEyeRight, leftEyeTop}}, vr::HmdRect2_t{{rightEyeLeft, rightEyeBottom}, {rightEyeRight, rightEyeTop}});
		// this requires reallocations so only do it when a finalization is not queued
		if(!needsDistortionFinalization){
			// make sure the latest changes get applied
			deviceProvider->SendVendorEvent(0, vr::VREvent_LensDistortionChanged, {}, 0);
			DriverLog("Sending finalized distortion update");
			// get max fov from the new profile
			DistortionProfileConstructor maxFovConstructor = DistortionProfileConstructor();
			maxFovConstructor.distortionSettings = distortionProfileConstructor.distortionSettings;
			maxFovConstructor.distortionSettings.maxFovX = 170;
			maxFovConstructor.distortionSettings.maxFovY = 170;
			maxFovConstructor.distortionSettings.maxFovOuter = 90;
			maxFovConstructor.distortionSettings.maxFovInner = 90;
			maxFovConstructor.distortionSettings.maxFovTop = 90;
			maxFovConstructor.distortionSettings.maxFovBottom = 90;
			// When FOV clamping is disabled on the main profile, keep FOV clamping enabled on the test instance.
			// Instead, take the results and multiply by 1.1 to approximate the unclamped profile.
			maxFovConstructor.distortionSettings.fovClamping = true;
			maxFovConstructor.LoadDistortionProfile(GetConfig().distortionProfile);
			maxFovConstructor.profile->GetProjectionRaw(vr::Eye_Left, &leftEyeLeft, &leftEyeRight, &leftEyeBottom, &leftEyeTop);
			double renderFovMaxX = (std::atan(leftEyeRight) - std::atan(leftEyeLeft)) * 180.0 / kPi;
			double renderFovMaxY = (std::atan(leftEyeTop) - std::atan(leftEyeBottom)) * 180.0 / kPi;
			// per edge maximums measured on the left eye, where left is outer and right is inner
			double renderFovMaxOuter = -std::atan(leftEyeLeft) * 180.0 / kPi;
			double renderFovMaxInner = std::atan(leftEyeRight) * 180.0 / kPi;
			double renderFovMaxTop = std::atan(leftEyeTop) * 180.0 / kPi;
			double renderFovMaxBottom = -std::atan(leftEyeBottom) * 180.0 / kPi;
			// When FOV clamping is disabled, multiply the test instance results by 1.1
			if(!GetConfig().fovClamping){
				renderFovMaxX *= 1.1;
				renderFovMaxY *= 1.1;
				renderFovMaxOuter *= 1.1;
				renderFovMaxInner *= 1.1;
				renderFovMaxTop *= 1.1;
				renderFovMaxBottom *= 1.1;
			}
			driverConfigLoader.info.renderFovMaxX = renderFovMaxX;
			driverConfigLoader.info.renderFovMaxY = renderFovMaxY;
			driverConfigLoader.info.renderFovMaxOuter = renderFovMaxOuter;
			driverConfigLoader.info.renderFovMaxInner = renderFovMaxInner;
			driverConfigLoader.info.renderFovMaxTop = renderFovMaxTop;
			driverConfigLoader.info.renderFovMaxBottom = renderFovMaxBottom;
			// update render target size
			uint32_t renderResolutionX, renderResolutionY;
			GetRecommendedRenderTargetSize(&renderResolutionX, &renderResolutionY);
			vr::VRServerDriverHost()->SetRecommendedRenderTargetSize(0, renderResolutionX, renderResolutionY);
		}
	}
	
	// Update combined FOV when distortion updates or eye rotation changes
	if(shouldUpdateDistortion || GetConfigOld().eyeRotation != GetConfig().eyeRotation){
		float leftEyeLeft, leftEyeRight, leftEyeTop, leftEyeBottom;
		distortionProfileConstructor.profile->GetProjectionRaw(vr::Eye_Left, &leftEyeLeft, &leftEyeRight, &leftEyeBottom, &leftEyeTop);
		float rightEyeLeft, rightEyeRight, rightEyeTop, rightEyeBottom;
		distortionProfileConstructor.profile->GetProjectionRaw(vr::Eye_Right, &rightEyeLeft, &rightEyeRight, &rightEyeBottom, &rightEyeTop);
		if(GetConfig().disableEye & 1 && GetConfig().disableEyeDecreaseFov){
			leftEyeRight = leftEyeTop = 0.000001f;
			leftEyeBottom = leftEyeLeft = -leftEyeTop;
		}
		if(GetConfig().disableEye & 2 && GetConfig().disableEyeDecreaseFov){
			rightEyeLeft = rightEyeTop = 0.000001f;
			rightEyeBottom = rightEyeRight = -rightEyeTop;
		}
		// calculate combined FOV from the full span of both eyes' clip planes, including eye rotation
		double combinedFovX = (std::atan(rightEyeRight) - std::atan(leftEyeLeft)) * 180.0 / kPi + GetConfig().eyeRotation * 2 + distortionProfileConstructor.profile->eyeRotationOffset * 2;
		double combinedFovY = (std::atan(leftEyeTop) - std::atan(leftEyeBottom)) * 180.0 / kPi;
		driverConfigLoader.info.combinedFovX = combinedFovX;
		driverConfigLoader.info.combinedFovY = combinedFovY;
		driverConfigLoader.info.needToWrite = true;
	}
	
	
	SetIPD((float)(GetConfig().ipd + GetConfig().ipdOffset) / 1000.f, (float)((GetConfig().eyeRotation + distortionProfileConstructor.profile->eyeRotationOffset) * kPi / 180.0f), (float)GetConfig().horizontalIPDOffset / 1000.f);
}


// a thread that is run every 5 seconds to test things with
void BaseHeadsetShim::TestThread(){
	while (isActive){
		testToggle = !testToggle;
		
		// DriverLog("TestToggle: %d\n", testToggle);
		
		
		// uncomment this to regenerate the distortion mesh which will cause stutters
		// deviceProvider->SendVendorEvent(0, vr::VREvent_LensDistortionChanged, {}, 0);
		
		vr::PropertyContainerHandle_t container = vr::VRProperties()->TrackedDeviceToPropertyContainer(0);
		
		
		// vr::VRProperties()->SetFloatProperty( container, vr::Prop_DisplayGCBlackClamp_Float, testToggle ? 0.00f : 0.02f);
		
		// float brightness = std::sin(now) * 0.5 + 0.5;
		// vr::VRProperties()->SetVec3Property(container, vr::Prop_DisplayColorMultLeft_Vector3, {brightness, brightness, brightness});
		// vr::VRProperties()->SetVec3Property(container, vr::Prop_DisplayColorMultRight_Vector3, {brightness, brightness, brightness});
		
		std::this_thread::sleep_for(std::chrono::milliseconds(5000));
	}
}