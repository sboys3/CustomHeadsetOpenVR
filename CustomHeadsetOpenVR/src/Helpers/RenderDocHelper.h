#pragma once

// Called every frame from the device provider's RunFrame to run the RenderDoc frame capture helper. When the enableRenderDocServerFrameCapture config option flips from false to true, the RenderDoc API is initialized if it hasn't been already, and a frame is captured
void RenderDocHelperRunFrame();