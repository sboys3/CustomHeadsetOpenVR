#include "RenderDocHelper.h"

#include <cstdint>

#include "../Config/Config.h"
#include "../Driver/DriverLog.h"
#include "MiscHelper.h"

#include "../../../ThirdParty/renderdoc_app.h"

// The RenderDoc API is only accessed from the driver main thread, so no locking is needed here.
static void* renderdocLibrary = nullptr;
static const RENDERDOC_API_1_7_0* renderdocApi = nullptr;
// if the RenderDoc API has been attempted to be initialized, regardless of success
static bool renderdocApiAttempted = false;

// the config value from the previous frame, used to detect when it flips to true
static bool wasEnabled = false;
// if a capture has been started and should be ended on the next frame
static bool captureStarted = false;

// Initializes the RenderDoc API if RenderDoc is injecting this process.
// This is only attempted once, subsequent calls return the result of the first attempt.
static bool EnsureRenderDocApiInitialized(){
	if(renderdocApiAttempted){
		return renderdocApi != nullptr;
	}
	renderdocApiAttempted = true;

	#ifdef _WIN32
	const char* renderdocLibraryName = "renderdoc.dll";
	#else
	const char* renderdocLibraryName = "librenderdoc.so";
	#endif

	// RenderDoc loads its library into the processes it is injected into, so this will only succeed if RenderDoc is present. Otherwise frame capture isn't possible and this stays disabled.
	renderdocLibrary = LibOpen(renderdocLibraryName);
	if(renderdocLibrary == nullptr){
		DriverLog("RenderDocHelper: RenderDoc library not found, frame capture disabled");
		return false;
	}

	pRENDERDOC_GetAPI getRenderDocApi = (pRENDERDOC_GetAPI)LibAddress(renderdocLibrary, "RENDERDOC_GetAPI");
	if(getRenderDocApi == nullptr){
		DriverLog("RenderDocHelper: RENDERDOC_GetAPI not found, frame capture disabled");
		LibClose(renderdocLibrary);
		renderdocLibrary = nullptr;
		return false;
	}

	void* apiPointers = nullptr;
	// 1.0.0 is the oldest API version and contains all of the functions used here,
	// newer versions of RenderDoc return a newer compatible API when an older version is requested
	if(!getRenderDocApi(eRENDERDOC_API_Version_1_0_0, &apiPointers) || apiPointers == nullptr){
		DriverLog("RenderDocHelper: failed to get the RenderDoc API, frame capture disabled");
		LibClose(renderdocLibrary);
		renderdocLibrary = nullptr;
		return false;
	}

	renderdocApi = (const RENDERDOC_API_1_7_0*)apiPointers;

	int major = 0;
	int minor = 0;
	int patch = 0;
	renderdocApi->GetAPIVersion(&major, &minor, &patch);
	DriverLog("RenderDocHelper: initialized RenderDoc API %d.%d.%d", major, minor, patch);

	return true;
}

void RenderDocHelperRunFrame(){
	bool enabled = driverConfig.enableRenderDocServerFrameCapture;

	if(captureStarted){
		// the capture was started on the previous frame, end it now so that exactly one frame is captured
		captureStarted = false;
		uint32_t result = renderdocApi->EndFrameCapture(nullptr, nullptr);
		DriverLog("RenderDocHelper: frame capture ended, result %u", result);
		return;
	}

	if(enabled && !wasEnabled){
		// the config flipped to true, start capturing the next frame
		if(EnsureRenderDocApiInitialized()){
			if(renderdocApi->IsFrameCapturing()){
				// starting a second capture while one is already in progress has undefined results
				DriverLog("RenderDocHelper: capture skipped because a capture is already in progress");
			}else{
				// null device and window act as wildcards matching any API rendering to any window
				renderdocApi->StartFrameCapture(nullptr, nullptr);
				captureStarted = true;
				DriverLog("RenderDocHelper: frame capture started");
			}
		}
	}

	wasEnabled = enabled;
}