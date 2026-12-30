
// Replaced with variable definitions pulled out of the original shader.
SHADER_VARIABLES

/*
// HLSL function stub generated

struct UnnamedInner {
	float4x4 matProj;
	float4x4 matInvProj;
	float4x4 matRendered0;
	float4x4 matRendered1; // new in 2.17.7
	float4x4 matInvRendered0;
	float4x4 matInvRendered1; // new in 2.17.7
	float4x4 matTexDetails;
};

struct Unnamed {
	uint nFrameId;
	uint nVsyncId;
	uint nPredictedVsyncId;
	uint a0;
	uint b0;
	uint b1;
	uint b2;
	uint b3;
	UnnamedInner eye[2];
};


cbuffer DistortConstantBuffer_t : register(b0) {
	float4x4 g_matInvRendered : packoffset(c0.x);
	float4x4 g_matInvRenderedProj : packoffset(c4.x);
	float4 g_vForegroundColor : packoffset(c8.x);
	float4 g_vEdgeColor : packoffset(c9.x);
	float4 g_vColorPrescaleLinear : packoffset(c10.x);
	float3 g_vColorPrescale : packoffset(c11.x);
	float g_flTime : packoffset(c11.w);
	float g_flBlackLevel : packoffset(c12.x);
	float g_bSceneTextureRequiresGammaToLinearConversion : packoffset(c12.y);
	float2 g_vMCInvSize : packoffset(c12.z);
	float g_flMCScale : packoffset(c13.x);
	float g_flMCOffset : packoffset(c13.y);
	float2 g_vLastFrameUncorrectedInvSize : packoffset(c13.z);
	float2 g_vColorWarpUvScale : packoffset(c14.x);
	float2 g_vColorWarpUvBias : packoffset(c14.z);
	float g_flGCScale : packoffset(c15.x);
	float g_flGCOffset : packoffset(c15.y);
	float g_bMCEnabled : packoffset(c15.z);
	float g_bGhostCorrectionEnabled : packoffset(c15.w);
	uint g_nEye : packoffset(c16.x);
	float g_flTargetNDCZ : packoffset(c16.y); // new in 2.17.7
	uint g_bSceneRotationOnlyReprojection : packoffset(c16.z); // new in 2.17.7
};

#ifndef NO_DISTORTION 
cbuffer SceneTextureIndexConstantBuffer_t : register(b2) {
	uint g_nSceneTextureIndex : packoffset(c0.x);
	Unnamed g_SceneTextureData[3] : packoffset(c1.x);
};
#endif


SamplerState g_sScene : register(s0); // can't disambiguate
//SamplerComparisonState g_sScene : register(s0); // can't disambiguate

Texture2D<float4> g_tScene0 : register(t0);
Texture2D<float4> g_tScene1 : register(t1);
Texture2D<float4> g_tScene2 : register(t2);
#ifndef NO_LAYER
Texture2D<float4> g_tLayer : register(t4);
#endif

#ifdef MURA_CORRECTION
Texture2D<float4> g_tMC : register(t5);
Texture2D<float4> g_tLastFrameUncorrected : register(t6);
Texture2D<float4> g_tGhostCorrectionTable : register(t7);
#endif



#define UV_TYPE float4
#ifdef NO_LAYER
#define UV_TYPE float2
#endif

struct InputStruct {
	float4 Position : SV_Position;
	UV_TYPE uv1 : TEXCOORD0;
	#ifndef NO_DISTORTION 
	UV_TYPE uv2 : TEXCOORD1;
	UV_TYPE uv3 : TEXCOORD2;
	#endif
	uint param4 : BLENDINDICES;
};

struct OutputStruct {
	float4 Target0 : SV_Target0;
};

*/

// effects that involve multiple channels must be done on the input image, not on the output image.
// this is because each channel in the output gos to different locations on the display.
// instead the effects must be processed on each input image sample.
float4 inputColorProcessor(float4 color){
	#ifdef SATURATION
	float grayScale = dot(color.rgb, float3(0.299, 0.587, 0.114));
	color.rgb = lerp(grayScale, color.rgb, SATURATION);
	#endif
	#ifdef COLOR_CORRECTION_MATRIX
	// this matrix converts from linear srgb to linear display p3 on the MeganeX
	// it can also be used for any additional color corrections
	color.rgb = mul(float3x3(COLOR_CORRECTION_MATRIX), color.rgb);
	// the display p3 curve is the same as srgb curve so the gamma correction is also correct
	#endif
	return color;
}

#ifdef FILTER_FXAA2CAS
#define FILTER_FXAA2
#endif

#ifdef FILTER_FXAA2
// replacing the sampling here with something that does not have as many artifacts as bilinear may help
// #define FxaaTexLod0(t, p) tex.SampleLevel(g_sScene, p, 0.0) 
// #define FxaaTexOff(t, p, o, r) tex.SampleLevel(g_sScene, p, 0.0, o)
#define FxaaTexLod0(tex, p, s) tex.SampleLevel(g_sScene, p, 0) 
#define FxaaTexOff(tex, p, o, r, s) tex.SampleLevel(g_sScene, p + (o * r), 0) 
// #define FxaaTexLod0(t, p, s) getTexel(tex, p, s) 
// #define FxaaTexOff(t, p, o, r, s) getTexel(tex, p + (o * r), s) 

// FXAA version 2
float4 FxaaPixelShader(
in float4 posPos,       // Output of FxaaVertexShader interpolated across screen.
in Texture2D<float4> tex,         // Input texture.
in float2 rcpFrame, // Constant {1.0/frameWidth, 1.0/frameHeight}.
in float2 dx, // uv derivative in the x direction
in float2 dy // uv derivative in the y direction
) {
	#define FXAA_REDUCE_MIN   (1.0/128.0)
	#define FXAA_REDUCE_MUL   (1.0/8.0)
	#define FXAA_SPAN_MAX     8.0
	// dx = normalize(dx);
	// dy = normalize(dy);
	float2 textureRez = 1.0/rcpFrame;
/*--------------------------------------------------------------------------*/
	float3 rgbNW = FxaaTexLod0(tex, posPos.zw, textureRez).xyz;
	float3 rgbNE = FxaaTexOff(tex, posPos.zw, int2(1,0), rcpFrame.xy, textureRez).xyz;
	float3 rgbSW = FxaaTexOff(tex, posPos.zw, int2(0,1), rcpFrame.xy, textureRez).xyz;
	float3 rgbSE = FxaaTexOff(tex, posPos.zw, int2(1,1), rcpFrame.xy, textureRez).xyz;
	float4 rgbM4  = FxaaTexLod0(tex, posPos.xy, textureRez).xyzw;
	float3 rgbM  = rgbM4.xyz;
	float rgbMA  = rgbM4.a;
	// return rgbM;
	// return float3(posPos.xy, 0);
/*--------------------------------------------------------------------------*/
	float3 luma = float3(0.299, 0.587, 0.114);
	float lumaNW = dot(rgbNW, luma);
	float lumaNE = dot(rgbNE, luma);
	float lumaSW = dot(rgbSW, luma);
	float lumaSE = dot(rgbSE, luma);
	float lumaM  = dot(rgbM,  luma);
/*--------------------------------------------------------------------------*/
	float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
	float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
/*--------------------------------------------------------------------------*/
	float2 dir; 
	dir.x = -((lumaNW + lumaNE) - (lumaSW + lumaSE));
	dir.y =  ((lumaNW + lumaSW) - (lumaNE + lumaSE));
/*--------------------------------------------------------------------------*/
	float dirReduce = max(
		(lumaNW + lumaNE + lumaSW + lumaSE) * (0.25 * FXAA_REDUCE_MUL),
		FXAA_REDUCE_MIN);
	float rcpDirMin = 1.0/(min(abs(dir.x), abs(dir.y)) + dirReduce);
	dir = min(float2( FXAA_SPAN_MAX,  FXAA_SPAN_MAX), 
		max(float2(-FXAA_SPAN_MAX, -FXAA_SPAN_MAX), 
		dir * rcpDirMin)) * rcpFrame.xy;
	// return float4(dir * 200, length(dir)*50, rgbMA);
/*--------------------------------------------------------------------------*/
	float3 rgbA = (1.0/2.0) * (
		FxaaTexLod0(tex, posPos.xy + dir * (1.0/3.0 - 0.5), textureRez).xyz +
		FxaaTexLod0(tex, posPos.xy + dir * (2.0/3.0 - 0.5), textureRez).xyz);
	float3 rgbB = rgbA * (1.0/2.0) + (1.0/4.0) * (
		FxaaTexLod0(tex, posPos.xy + dir * (0.0/3.0 - 0.5), textureRez).xyz +
		FxaaTexLod0(tex, posPos.xy + dir * (3.0/3.0 - 0.5), textureRez).xyz);
	float lumaB = dot(rgbB, luma);
	float3 output;
	if((lumaB < lumaMin) || (lumaB > lumaMax)){
		output = rgbA;
	}else{
		output = rgbB;
	}
	
	#ifdef FILTER_FXAA2CAS
	// #define CAS_SHARPENING 1.0
	// #define CAS_CONTRAST 1.0
	#ifdef CAS_SHARPENING
	// do a similar filter to the one used in CAS using the existing samples as much as possible
	// fetch a 3x3 neighborhood around the pixel 'e',
	//   a b c
	//  d (e) f
	//   g h i
	float3 a = rgbNW;
	float3 b = FxaaTexOff(tex, posPos.xy, float2(0, -1), rcpFrame.xy, textureRez).xyz;
	float3 c = rgbNE;
	float3 d = FxaaTexOff(tex, posPos.xy, float2(-1, 0), rcpFrame.xy, textureRez).xyz;
	float3 e = output;
	float3 f = FxaaTexOff(tex, posPos.xy, float2(1, 0), rcpFrame.xy, textureRez).xyz;
	float3 g = rgbSW;
	float3 h = FxaaTexOff(tex, posPos.xy, float2(0, 1), rcpFrame.xy, textureRez).xyz;
	float3 i = rgbSE;
	float3 mnRGB = min(min(min(d, e), min(f, b)), h);
	float3 mnRGB2 = min(mnRGB, min(min(a, c), min(g, i)));
	mnRGB += mnRGB2;
	float3 mxRGB = max(max(max(d, e), max(f, b)), h);
	float3 mxRGB2 = max(mxRGB, max(max(a, c), max(g, i)));
	mxRGB += mxRGB2;
	float3 rcpMRGB = rcp(mxRGB);
	float3 ampRGB = saturate(min(mnRGB, 2.0 - mxRGB) * rcpMRGB);
	ampRGB = rsqrt(ampRGB);
	float peak = 8.0 - 3.0 * CAS_CONTRAST;
	float3 wRGB = -rcp(ampRGB * peak);
	float3 rcpWeightRGB = rcp(1.0 + 4.0 * wRGB);
	float3 window = (b + d) + (f + h);
	float3 outColor = saturate((window * wRGB + e) * rcpWeightRGB);
	output = lerp(e, outColor, CAS_SHARPENING);
	
	#endif
	#else // FILTER_FXAA2CAS
	
	// #define sharp_strength 1
	// #define sharp_clamp 0.05
	#ifdef sharp_strength 
	// do a similar operation to luma sharpen using the existing luma values
	#if 1
	float blur_ori = (lumaNW + lumaNE + lumaSW + lumaSE) * 0.25;
	float sharp_luma = dot(output, luma) - blur_ori;
	sharp_luma *= sharp_strength;
	sharp_luma = clamp(sharp_luma, -sharp_clamp, sharp_clamp);
	output += sharp_luma;
	#else
	// non-luma test
	float3 blur_ori = (rgbNW + rgbNE + rgbSW + rgbSE) * 0.25;
	float3 sharp_luma = output - blur_ori;
	sharp_luma *= sharp_strength;
	sharp_luma = clamp(sharp_luma, -sharp_clamp, sharp_clamp);
	output += sharp_luma;
	#endif
	#endif
	
	#endif // FILTER_FXAA2CAS
	
	return float4(output, rgbMA);
}
#endif

#ifdef FILTER_LUMASHARPEN
/*
uniform float sharp_strength <
	ui_type = "drag";
	ui_min = 0.1; ui_max = 3.0;
	ui_tooltip = "Strength of the sharpening";
> = 0.65;
uniform float sharp_clamp <
	ui_type = "drag";
	ui_min = 0.0; ui_max = 1.0; ui_step = 0.005;
	ui_tooltip = "Limits maximum amount of sharpening a pixel receives";
> = 0.035;
uniform int pattern <
	ui_type = "combo";
	ui_items = "Fast\0Normal\0Wider\0Pyramid shaped\0";
	ui_tooltip = "Choose a sample pattern";
> = 1;
uniform float offset_bias <
	ui_type = "drag";
	ui_min = 0.0; ui_max = 6.0;
	ui_tooltip = "Offset bias adjusts the radius of the sampling pattern. I designed the pattern for offset_bias 1.0, but feel free to experiment.";
> = 1.0;
uniform bool show_sharpen <
	ui_tooltip = "Visualize the strength of the sharpen (multiplied by 4 to see it better)";
> = false;
*/
// #define sharp_strength 1.5
// #define sharp_clamp 0.1
// #define pattern 1
// #define offset_bias 1.0
#define show_sharpen false

#define tex2D(tex, uv) tex.SampleLevel(g_sScene, uv, 0)

   /*-----------------------------------------------------------.
  /                      Developer settings                     /
  '-----------------------------------------------------------*/
#define CoefLuma float3(0.2126, 0.7152, 0.0722)      // BT.709 & sRBG luma coefficient (Monitors and HD Television)
//#define CoefLuma float3(0.299, 0.587, 0.114)       // BT.601 luma coefficient (SD Television)
//#define CoefLuma float3(1.0/3.0, 1.0/3.0, 1.0/3.0) // Equal weight coefficient
   /*-----------------------------------------------------------.
  /                          Main code                          /
  '-----------------------------------------------------------*/
float4 LumaSharpenPass(in Texture2D<float4> tex, in float2 uv, in float2 inverseTextureSize){
	// -- Get the original pixel --
	float4 ori4 = tex2D(tex, uv); // ori = original pixel
	float3 ori = ori4.rgb; // ori = original pixel
	// -- Combining the strength and luma multipliers --
	float3 sharp_strength_luma = (CoefLuma * sharp_strength); //I'll be combining even more multipliers with it later on
	/*-----------------------------------------------------------.
	/                       Sampling patterns                     /
	'-----------------------------------------------------------*/
	float3 blur_ori;
	//   [ NW,   , NE ] Each texture lookup (except ori)
	//   [   ,ori,    ] samples 4 pixels
	//   [ SW,   , SE ]
	// -- Pattern 1 -- A (fast) 7 tap gaussian using only 2+1 texture fetches.
	if (pattern == 0){
		// -- Gaussian filter --
		//   [ 1/9, 2/9,    ]     [ 1 , 2 ,   ]
		//   [ 2/9, 8/9, 2/9]  =  [ 2 , 8 , 2 ]
		//   [    , 2/9, 1/9]     [   , 2 , 1 ]
		blur_ori  = tex2D(tex, uv + (inverseTextureSize / 3.0) * offset_bias).rgb;  // North West
		blur_ori += tex2D(tex, uv + (-inverseTextureSize / 3.0) * offset_bias).rgb; // South East
		//blur_ori += tex2D(tex, uv + (inverseTextureSize / 3.0) * offset_bias); // North East
		//blur_ori += tex2D(tex, uv + (-inverseTextureSize / 3.0) * offset_bias); // South West
		blur_ori /= 2;  //Divide by the number of texture fetches
		sharp_strength_luma *= 1.5; // Adjust strength to aproximate the strength of pattern 2
	}
	// -- Pattern 2 -- A 9 tap gaussian using 4+1 texture fetches.
	if (pattern == 1){
		// -- Gaussian filter --
		//   [ .25, .50, .25]     [ 1 , 2 , 1 ]
		//   [ .50,   1, .50]  =  [ 2 , 4 , 2 ]
		//   [ .25, .50, .25]     [ 1 , 2 , 1 ]
		blur_ori  = tex2D(tex, uv + float2(inverseTextureSize.x, -inverseTextureSize.y) * 0.5 * offset_bias).rgb; // South East
		blur_ori += tex2D(tex, uv - inverseTextureSize * 0.5 * offset_bias).rgb;  // South West
		blur_ori += tex2D(tex, uv + inverseTextureSize * 0.5 * offset_bias).rgb; // North East
		blur_ori += tex2D(tex, uv - float2(inverseTextureSize.x, -inverseTextureSize.y) * 0.5 * offset_bias).rgb; // North West
		blur_ori *= 0.25;  // ( /= 4) Divide by the number of texture fetches
	}
	// -- Pattern 3 -- An experimental 17 tap gaussian using 4+1 texture fetches.
	if (pattern == 2){
		// -- Gaussian filter --
		//   [   , 4 , 6 ,   ,   ]
		//   [   ,16 ,24 ,16 , 4 ]
		//   [ 6 ,24 ,   ,24 , 6 ]
		//   [ 4 ,16 ,24 ,16 ,   ]
		//   [   ,   , 6 , 4 ,   ]
		blur_ori  = tex2D(tex, uv + inverseTextureSize * float2(0.4, -1.2) * offset_bias).rgb;  // South South East
		blur_ori += tex2D(tex, uv - inverseTextureSize * float2(1.2, 0.4) * offset_bias).rgb; // West South West
		blur_ori += tex2D(tex, uv + inverseTextureSize * float2(1.2, 0.4) * offset_bias).rgb; // East North East
		blur_ori += tex2D(tex, uv - inverseTextureSize * float2(0.4, -1.2) * offset_bias).rgb; // North North West
		blur_ori *= 0.25;  // ( /= 4) Divide by the number of texture fetches
		sharp_strength_luma *= 0.51;
	}
	// -- Pattern 4 -- A 9 tap high pass (pyramid filter) using 4+1 texture fetches.
	if (pattern == 3){
		// -- Gaussian filter --
		//   [ .50, .50, .50]     [ 1 , 1 , 1 ]
		//   [ .50,    , .50]  =  [ 1 ,   , 1 ]
		//   [ .50, .50, .50]     [ 1 , 1 , 1 ]
		blur_ori  = tex2D(tex, uv + float2(0.5 * inverseTextureSize.x, -inverseTextureSize.y * offset_bias)).rgb;  // South South East
		blur_ori += tex2D(tex, uv + float2(offset_bias * -inverseTextureSize.x, 0.5 * -inverseTextureSize.y)).rgb; // West South West
		blur_ori += tex2D(tex, uv + float2(offset_bias * inverseTextureSize.x, 0.5 * inverseTextureSize.y)).rgb; // East North East
		blur_ori += tex2D(tex, uv + float2(0.5 * -inverseTextureSize.x, inverseTextureSize.y * offset_bias)).rgb; // North North West
		//blur_ori += (2 * ori); // Probably not needed. Only serves to lessen the effect.
		blur_ori /= 4.0;  //Divide by the number of texture fetches
		sharp_strength_luma *= 0.666; // Adjust strength to aproximate the strength of pattern 2
	}
	/*-----------------------------------------------------------.
	/                            Sharpen                          /
	'-----------------------------------------------------------*/
	// -- Calculate the sharpening --
	float3 sharp = ori - blur_ori;  //Subtracting the blurred image from the original image
#if 0 //older CeeJay 1.4 code (included here because the new code while faster can be difficult to understand)
	// -- Adjust strength of the sharpening --
	float sharp_luma = dot(sharp, sharp_strength_luma); //Calculate the luma and adjust the strength
	// -- Clamping the maximum amount of sharpening to prevent halo artifacts --
	sharp_luma = clamp(sharp_luma, -sharp_clamp, sharp_clamp);  //TODO Try a curve function instead of a clamp
#else //new code
	// -- Adjust strength of the sharpening and clamp it--
	float4 sharp_strength_luma_clamp = float4(sharp_strength_luma * (0.5 / sharp_clamp),0.5); //Roll part of the clamp into the dot
	//sharp_luma = saturate((0.5 / sharp_clamp) * sharp_luma + 0.5); //scale up and clamp
	float sharp_luma = saturate(dot(float4(sharp,1.0), sharp_strength_luma_clamp)); //Calculate the luma, adjust the strength, scale up and clamp
	sharp_luma = (sharp_clamp * 2.0) * sharp_luma - sharp_clamp; //scale down
#endif
	// -- Combining the values to get the final sharpened pixel	--
	float3 outputcolor = ori + sharp_luma;    // Add the sharpening to the the original.
	/*-----------------------------------------------------------.
	/                     Returning the output                    /
	'-----------------------------------------------------------*/
	if (show_sharpen){
		//outputcolor = abs(sharp * 4.0);
		outputcolor = saturate(0.5 + (sharp_luma * 4.0)).rrr;
	}
	// return saturate(outputcolor);
	return float4(outputcolor, ori4.a);
}
#endif

#ifdef FILTER_CAS
// uniform float Sharpening <
// 	ui_type = "drag";
//     ui_label = "Sharpening intensity";
//     ui_tooltip = "Adjusts sharpening intensity by averaging the original pixels to the sharpened result.  1.0 is the unmodified default.";
// 	ui_min = 0.0; ui_max = 1.0;
// > = 1.0;
//
// uniform float Contrast <
// 	ui_type = "drag";
//     ui_label = "Contrast Adaptation";
//     ui_tooltip = "Adjusts the range the shader adapts to high contrast (0 is not all the way off).  Higher values = more high contrast sharpening.";
// 	ui_min = 0.0; ui_max = 1.0;
// > = 0.0;

// #define CAS_SHARPENING 1.0
// #define CAS_CONTRAST 1.0

#define tex2Doffset(tex, p, o, r) tex.SampleLevel(g_sScene, p + (o * r), 0) 
float4 CASPass(in Texture2D<float4> sTexColor, float2 texcoord, in float2 inverseTextureSize){    
    // fetch a 3x3 neighborhood around the pixel 'e',
    //  a b c
    //  d(e)f
    //  g h i
    float3 a = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(-1, -1)).rgb;
    float3 b = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(0, -1)).rgb;
    float3 c = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(1, -1)).rgb;
    float3 d = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(-1, 0)).rgb;
    float4 z = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(0, 0)).rgba;
    float3 f = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(1, 0)).rgb;
    float3 g = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(-1, 1)).rgb;
    float3 h = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(0, 1)).rgb;
    float3 i = tex2Doffset(sTexColor, texcoord, inverseTextureSize, float2(1, 1)).rgb;
	float3 e = z.rgb;
	// Soft min and max.
	//  a b c             b
	//  d e f * 0.5  +  d e f * 0.5
	//  g h i             h
    // These are 2.0x bigger (factored out the extra multiply).
    float3 mnRGB = min(min(min(d, e), min(f, b)), h);
    float3 mnRGB2 = min(mnRGB, min(min(a, c), min(g, i)));
    mnRGB += mnRGB2;

    float3 mxRGB = max(max(max(d, e), max(f, b)), h);
    float3 mxRGB2 = max(mxRGB, max(max(a, c), max(g, i)));
    mxRGB += mxRGB2;

    // Smooth minimum distance to signal limit divided by smooth max.
    float3 rcpMRGB = rcp(mxRGB);
    float3 ampRGB = saturate(min(mnRGB, 2.0 - mxRGB) * rcpMRGB);    
    
    // Shaping amount of sharpening.
    ampRGB = rsqrt(ampRGB);
    
    float peak = 8.0 - 3.0 * CAS_CONTRAST;
    float3 wRGB = -rcp(ampRGB * peak);

    float3 rcpWeightRGB = rcp(1.0 + 4.0 * wRGB);

    //                          0 w 0
    //  Filter shape:           w 1 w
    //                          0 w 0  
    float3 window = (b + d) + (f + h);
    float3 outColor = saturate((window * wRGB + e) * rcpWeightRGB);
    return float4(lerp(e, outColor, CAS_SHARPENING), z.a);
}
#endif

//#define PACKED_FOVEATION

#ifdef NO_DISTORTION
// Not supported currently
#undef PACKED_FOVEATION
#endif


#ifdef PACKED_FOVEATION

// All code gated by PACKED_FOVEATION is available under the MIT license
/**
Copyright 2026 SBoys3

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the “Software”), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/


// Inverse of the forward's 16-bit quantization: code [0, 65535] -> [-1, 1].
float quatComponentFrom16(uint v)
{
	return float(v) * (2.0 / 65535.0) - 1.0;
}

// Rotate a direction vector by a unit quaternion: v' = q v q^-1
float3 quatRotate(float4 q, float3 v)
{
	float3 t = 2.0 * cross(q.xyz, v);
	return v + cross(q.xyz, t) + t * q.w;
}


#ifndef PACKED_FOVEATION_DATA_PIXEL_SIZE
#define PACKED_FOVEATION_DATA_PIXEL_SIZE 5
#endif

// Rebuild the reproject quaternion the forward packed as 3 x 16-bit components
// (x, y, z), one bit per color channel across 16 pixels
float4 readQuat1BitPerChannel(Texture2D tex, inout bool valid, in int2 intOffset){
	intOffset += (uint)PACKED_FOVEATION_DATA_PIXEL_SIZE / (uint)2;
	uint value = 0;// current 16-bit accumulator
	uint offset = 0;// bit offset in value
	float3 rgb = 0;//rgb data from texture
	// x: px 0-4 (all 3 channels) + R of px5 = 16 bits; px5's G/B
	// are skipped here and re-used to seed y below.
	for (uint px1 = 0u; px1 < 6u; px1++){
		rgb = tex.Load(int3(intOffset.x + px1 * PACKED_FOVEATION_DATA_PIXEL_SIZE, intOffset.y, 0)).rgb;
		value |= (uint)(rgb.r > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
		if(px1 < 5){
			value |= (uint)(rgb.g > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
			value |= (uint)(rgb.b > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
		}
	}
	// 0b1110010101010101 auto disable marker
	if(value == 58709){
		valid = false;
		return float4(0, 0, 0, 1);
	}
	uint ux = value;
	// y: px5's leftover G/B + px 6-9 (all 3) + R/G of px10 = 16
	value = (uint)(rgb.g > PACKED_FOVEATION_DATA_THRESHOLD);
	value |= (uint)(rgb.b > PACKED_FOVEATION_DATA_THRESHOLD) << 1;
	offset = 2;
	for (uint px2 = 6u; px2 < 11u; px2++){
		rgb = tex.Load(int3(intOffset.x + px2 * PACKED_FOVEATION_DATA_PIXEL_SIZE, intOffset.y, 0)).rgb;
		value |= (uint)(rgb.r > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
		value |= (uint)(rgb.g > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
		if(px2 < 10){
			value |= (uint)(rgb.b > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
		}
	}
	uint uy = value;
	// z: px10's leftover B + px 11-15 (all 3) = 16 bits
	value = (uint)(rgb.b > PACKED_FOVEATION_DATA_THRESHOLD);
	offset = 1;
	for (uint px3 = 11u; px3 < 16u; px3++){
		rgb = tex.Load(int3(intOffset.x + px3 * PACKED_FOVEATION_DATA_PIXEL_SIZE, intOffset.y, 0)).rgb;
		value |= (uint)(rgb.r > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
		value |= (uint)(rgb.g > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
		value |= (uint)(rgb.b > PACKED_FOVEATION_DATA_THRESHOLD) << (offset++);
	}
	uint uz = value;
	// Dequantize to [-1,1]; recompute w
	float qx = quatComponentFrom16(ux);
	float qy = quatComponentFrom16(uy);
	float qz = quatComponentFrom16(uz);
	float qw = sqrt(max(0.0, 1.0 - (qx*qx + qy*qy + qz*qz)));
	if(qw < 0.7071){
		#ifdef PACKED_FOVEATION_DISABLE_FOR_INVALID_DATA
		valid = false;
		#endif
		// return forward for quaternions more than 90 degrees
		return float4(0, 0, 0, 1);
	}
	return normalize(float4(qx, qy, qz, qw));
}

// Inverse: background uv -> packed uv
float2 packedFoveationInvMap(float2 bgUv, float foveaW, float foveaH, float cellSide,
                             float type1Cells, float type1GridW, float type2GridW)
{
	float2 gridPos = bgUv * PACKED_FOVEATION_GRID;
	float bgCol = clamp(floor(gridPos.x), 0.0, PACKED_FOVEATION_GRID - 1.0);
	float bgRow = clamp(floor(gridPos.y), 0.0, PACKED_FOVEATION_GRID - 1.0);
	float insetX = 0.5 + (clamp(gridPos.x - bgCol, 0.0, 1.0) - 0.5) * PACKED_FOVEATION_CELL_SAMPLE_SCALE;
	float insetY = 0.5 + (clamp(gridPos.y - bgRow, 0.0, 1.0) - 0.5) * PACKED_FOVEATION_CELL_SAMPLE_SCALE;
	float cellIndex = bgRow * PACKED_FOVEATION_GRID + bgCol;
	float2 composite;
#ifdef PACKED_FOVEATION_CENTERED
	float foveaX0 = (1.0 - foveaW) * 0.5;
	float foveaX1 = (1.0 + foveaW) * 0.5;
	float foveaY1 = (1.0 + foveaH) * 0.5;
	float regionOffset;
	// cell-index -> region; ordered LEFT, BOTTOM, TOP, RIGHT
	// every region decodes in two tests:
	//   [0, type1Cells) LEFT          [type1Cells, CELLS*0.5) BOTTOM
	//   [CELLS*0.5, CELLS-type1Cells) TOP   [CELLS-type1Cells, CELLS) RIGHT
	if(cellIndex < PACKED_FOVEATION_CELLS * 0.5)
	{
		if(cellIndex < type1Cells)
		{
			// LEFT: full-height strip beside the fovea, bottom-left at (0, 0)
			composite.x = fmod(cellIndex, type1GridW) * cellSide;
			composite.y = floor(cellIndex / type1GridW) * cellSide;
		}
		else
		{
			// BOTTOM: cap below the fovea, bottom-left at (foveaX0, 0)
			regionOffset = cellIndex - type1Cells;
			composite.x = foveaX0 + fmod(regionOffset, type2GridW) * cellSide;
			composite.y = floor(regionOffset / type2GridW) * cellSide;
		}
	}
	else
	{
		if(cellIndex < PACKED_FOVEATION_CELLS - type1Cells)
		{
			// TOP: cap above the fovea, bottom-left at (foveaX0, foveaY1)
			regionOffset = cellIndex - PACKED_FOVEATION_CELLS * 0.5;
			composite.x = foveaX0 + fmod(regionOffset, type2GridW) * cellSide;
			composite.y = foveaY1 + floor(regionOffset / type2GridW) * cellSide;
		}
		else
		{
			// RIGHT: full-height strip beside the fovea, bottom-left at (foveaX1, 0)
			regionOffset = cellIndex - (PACKED_FOVEATION_CELLS - type1Cells);
			composite.x = foveaX1 + fmod(regionOffset, type1GridW) * cellSide;
			composite.y = floor(regionOffset / type1GridW) * cellSide;
		}
	}
	composite = composite + float2(insetX * cellSide, insetY * cellSide);
#else
	if(cellIndex < type1Cells)
	{
		// TOP: cells 0..type1Cells-1 in a type1GridW-wide grid, in the strip
		// above the foveated corner (bottom-left at 0, foveaH)
		float regionCol = fmod(cellIndex, type1GridW);
		float regionRow = floor(cellIndex / type1GridW);
		composite.x = (0.0 + regionCol * cellSide) + insetX * cellSide;
		composite.y = (foveaH + regionRow * cellSide) + insetY * cellSide;
	}
	else
	{
		// SIDE: the remaining cells in a type2GridW-wide grid, in the strip
		// beside the foveated corner (bottom-left at foveaW, 0)
		float regionOffset = cellIndex - type1Cells;
		float regionCol = fmod(regionOffset, type2GridW);
		float regionRow = floor(regionOffset / type2GridW);
		composite.x = (foveaW + regionCol * cellSide) + insetX * cellSide;
		composite.y = (0.0 + regionRow * cellSide) + insetY * cellSide;
	}
#endif
	return composite;
}

#endif

float4 filteredSample(in Texture2D<float4> tex, in float2 uv, in float2 dx, in float2 dy, in float4 textureRange, in InputStruct IN, in bool isScene, in int2 textureSize){
	float2 inverseTextureSize = float2(1.0/textureSize.x, 1.0/textureSize.y);
	#ifdef FILTER_FXAA2
	// FXAA 2
	// This uses FXAA as an upsampling method. It has some artifacts, but generally works OK.
	// #define FXAA_SUBPIX_SHIFT (1.0/4.0)
	#define FXAA_SUBPIX_SHIFT 0
	float4 posPos = float4(uv, uv - (inverseTextureSize * (0.5 + FXAA_SUBPIX_SHIFT)));
	float4 color = FxaaPixelShader(posPos, tex, inverseTextureSize, dx, dy);
	#elif defined(FILTER_LUMASHARPEN)
	float4 color = LumaSharpenPass(tex, uv, inverseTextureSize);
	#elif defined(FILTER_CAS)
	float4 color = CASPass(tex, uv, inverseTextureSize);
	#elif defined(FILTER_NEARESTNEIGHBOR)
	float4 color = tex.SampleLevel(g_sScene, (round(uv * textureSize - 0.5) + 0.5) * inverseTextureSize, 0);
	#else
	// standard bilinear
	float4 color = tex.SampleLevel(g_sScene, uv, 0);
	#endif
	return color;
}

// #define FILTER_NEARESTNEIGHBOR
float4 sampleSceneTexture(in Texture2D<float4> tex, in float2 uv, in float2 dx, in float2 dy, in float4 textureRange, in InputStruct IN, in bool isScene){
	#if defined(FILTER_FXAA2) || defined(FILTER_LUMASHARPEN) || defined(FILTER_NEARESTNEIGHBOR) || defined(FILTER_CAS) || defined(PACKED_FOVEATION)
	int2 textureSize = int2(1024,1024);
	tex.GetDimensions(textureSize.x, textureSize.y);
	#endif // if defined filters or packed foveation
	
	float2 origOrigUV = uv;
	
	#ifdef PACKED_FOVEATION
	bool isFovea = false;
	float4 foveaColor = 0; // used for transitioning foveia region
	if(isScene){
		// Get the offset of the start of the image for reading data.
		float2 dataOffset = (textureRange.xy - float2(textureRange.z, textureRange.w));
		int2 intOffset = int2(0, 0) + dataOffset * textureSize;
		
		// offset samples that would hit the data to outside the data
		float2 safeOffset = dataOffset + PACKED_FOVEATION_DATA_PIXEL_SIZE * (float2(16,1) * float2(1.2,2)/*multiply to ensure nothing gets sampled*/) / (float2)textureSize;
		
		
		// Map from the full texture to the eye's own [-1,1] space.
		uv -= textureRange.xy;
		uv /= textureRange.zw;
		float2 origUv = uv;
		
		float2 centerSize = float2(PACKED_FOVEATION_CENTER_SIZE);
		
		
		bool valid = true;
		// Read back the relative rotation the forward packed into the data row.
		float4 camQuat = readQuat1BitPerChannel(tex, valid, intOffset);
		
		if(valid){
			
			// Foveation ray: the eye's own uv is unprojected directly with the
			// eye's inverse projection to get this pixel's view ray.
			float4 fovPnear = mul(g_SceneTextureData[IN.param4].eye[g_nEye].matInvProj, float4(origUv, 0.0, 1.0));
			float4 fovPfar = mul(g_SceneTextureData[IN.param4].eye[g_nEye].matInvProj, float4(origUv, 1.0, 1.0));
			float3 fovRay = normalize(fovPfar.xyz / fovPfar.w - fovPnear.xyz / fovPnear.w);
			
			// Reproject the ray into the foveation camera's space with the quaternion
			float3 fovDir = quatRotate(camQuat, fovRay);
			
			// Project onto the foveation image plane with its fov.
			float fovDepth = -fovDir.z;
			float2 fovImage = float2(-1.0, -1.0);
			if(fovDepth > 0.0){
				fovImage = float2(fovDir.x / fovDepth * PACKED_FOVEATION_INV_TAN_X,
								fovDir.y / fovDepth * PACKED_FOVEATION_INV_TAN_Y) * 0.5 + 0.5;
			}
			
			// If the ray is part of the foveation camera
			if(fovDepth > 0.0 && fovImage.x >= 0.0 && fovImage.x < 1.0 && fovImage.y >= 0.0 && fovImage.y < 1.0){
				#ifdef PACKED_FOVEATION_CENTERED
				// centred box sits on the composite centre -> native (0,0)
				float2 foveaOrigin = float2(0.0, 0.0);
				#else
				// corner box at the composite origin -> native (sx-1, sy-1)
				float2 foveaOrigin = -(1.0 - centerSize);
				#endif
				fovImage -= 0.5;
				uv = (fovImage * 2.0) * centerSize * PACKED_FOVEATION_FOVEA_SAMPLE_SCALE + foveaOrigin;
				isFovea = true;
				#ifdef PACKED_FOVEATION_FOVEA_TRANSITION
				// Blend the fovea edge with the background
				float2 centerDistance = abs(fovImage);
				float sideDistance = 0.5 - max(centerDistance.x, centerDistance.y);
				if(sideDistance < PACKED_FOVEATION_FOVEA_TRANSITION){
					// Back into the texture's full range.
					uv *= textureRange.zw;
					uv += textureRange.xy;
					foveaColor.xyz = filteredSample(tex, uv, dx, dy, textureRange, IN, isScene, textureSize).xyz;
					foveaColor.a = sideDistance / PACKED_FOVEATION_FOVEA_TRANSITION;
  					// Also sample background
					isFovea = false;
				}
				#endif // PACKED_FOVEATION_FOVEA_TRANSITION
			}
			if(!isFovea){
				// Background: this pixel's point in its packed cell
				float2 unpackedUV = float2(origUv.x * 0.5 + 0.5, origUv.y * 0.5 + 0.5);
				float2 packedUV = packedFoveationInvMap(unpackedUV, centerSize.x, centerSize.y,
					PACKED_FOVEATION_CELL_SIDE, PACKED_FOVEATION_TYPE1_CELLS,
					PACKED_FOVEATION_TYPE1_GRID_W, PACKED_FOVEATION_TYPE2_GRID_W);
				if(packedUV.x < safeOffset.x && packedUV.y < safeOffset.y){
					packedUV.y = safeOffset.y;
				}
				uv = packedUV * 2.0 - 1.0;
			}
		}
		
		// Back into the texture's full range.
		uv *= textureRange.zw;
		uv += textureRange.xy;
	}
	#endif // PACKED_FOVEATION
	
	#if defined(FILTER_FXAA2) || defined(FILTER_LUMASHARPEN) || defined(FILTER_NEARESTNEIGHBOR) || defined(FILTER_CAS)
	
	float4 color;
	
	#ifdef FILTER_HORIZONTAL_PERCENT
	float2 filterCover = float2(FILTER_HORIZONTAL_PERCENT * 0.01, FILTER_VERTICAL_PERCENT * 0.01);
	bool2 filterCoverTest = abs(origOrigUV.xy - textureRange.xy) > filterCover * textureRange.zw;
	#ifdef PACKED_FOVEATION
	if(!isFovea && (filterCoverTest.x | filterCoverTest.y)){
	#else // PACKED_FOVEATION
	if(filterCoverTest.x | filterCoverTest.y){
	#endif // PACKED_FOVEATION
		// skip filter outside covered amount
		color = tex.SampleLevel(g_sScene, uv, 0);
	}else{
	#endif // FILTER_HORIZONTAL_PERCENT
	
		color = filteredSample(tex, uv, dx, dy, textureRange, IN, isScene, textureSize);
	
	#ifdef FILTER_HORIZONTAL_PERCENT
	}
	#endif
	#else // if defined filters
	// standard bilinear
	float4 color = tex.SampleLevel(g_sScene, uv, 0);
	#endif // if defined filters
	
	#if defined(PACKED_FOVEATION) && defined(PACKED_FOVEATION_FOVEA_TRANSITION)
	color.xyz = lerp(color.xyz, foveaColor.xyz, foveaColor.a);
	#endif
	return inputColorProcessor(color);
}

float4 sampleSceneTextureBasic(in Texture2D<float4> tex, in float2 uv, in float2 dx, in float2 dy){
	float4 color = tex.SampleLevel(g_sScene, uv, 0);
	return inputColorProcessor(color);
}

OutputStruct main(in InputStruct IN)
{
	OutputStruct OUT = (OutputStruct)0;
	
	
	uint2 outputPixel = uint2(IN.Position.xy);
	
	#ifndef NO_DISTORTION
	
	float2 uvDx = ddx(IN.uv2.xy);
	float2 uvDy = ddy(IN.uv2.xy);
	float2 uvDxOverlay = ddx(IN.uv2.zw);
	float2 uvDyOverlay = ddy(IN.uv2.zw);
	int2 outputPixelOdd2D = uint2(frac(outputPixel/2.0f)*2.0f) % 2;
	
	#ifdef SUBPIXEL_SHIFT_MEGANEX8K
	// do subpixel offsets
	// https://www.shadertoy.com/view/Wcd3D7
	// only the y direction is done because the x direction is already done by global offsets in the UVs
	bool outputPixelOdd = outputPixelOdd2D.x == 0;
	float2 offsetAmountY = uvDy * 0.25f;
	float2 offsetAmountYOverlay = uvDyOverlay * 0.25f;
	// if(frac(g_flTime)>0.5){
	// 	offsetAmountY = 100;
	// }
	// I am not sure why the red subpixel is flipped vs the shadertoy, but it seems correct in testing
	if(outputPixelOdd){
		IN.uv1.xy += -offsetAmountY;
		IN.uv2.xy +=  offsetAmountY;
		IN.uv3.xy += -offsetAmountY;
		
		IN.uv1.zw += -offsetAmountYOverlay;
		IN.uv2.zw +=  offsetAmountYOverlay;
		IN.uv3.zw += -offsetAmountYOverlay;
	}else{
		IN.uv1.xy +=  offsetAmountY;
		IN.uv2.xy += -offsetAmountY;
		IN.uv3.xy +=  offsetAmountY;
		
		IN.uv1.zw +=  offsetAmountYOverlay;
		IN.uv2.zw += -offsetAmountYOverlay;
		IN.uv3.zw +=  offsetAmountYOverlay;
	}
	#endif
	
	#ifdef SUBPIXEL_SHIFT_DREAMAIR
	// do subpixel offsets
	// https://www.shadertoy.com/view/Wcd3D7
	// only the y direction is done because the x direction is already done by global offsets in the UVs
	bool outputPixelOdd = outputPixelOdd2D.x == 0;
	float2 offsetAmountY = uvDy * 0.25f;
	float2 offsetAmountYOverlay = uvDyOverlay * 0.25f;
	// if(frac(g_flTime)>0.5){
		// offsetAmountY *= 100;
		// offsetAmountY *= 0;
		// offsetAmountY *= -1;
	// }
	if(!outputPixelOdd){
		IN.uv1.xy += -offsetAmountY;
		IN.uv2.xy +=  offsetAmountY;
		IN.uv3.xy += -offsetAmountY;
		
		IN.uv1.zw += -offsetAmountYOverlay;
		IN.uv2.zw +=  offsetAmountYOverlay;
		IN.uv3.zw += -offsetAmountYOverlay;
	}else{
		IN.uv1.xy +=  offsetAmountY;
		IN.uv2.xy += -offsetAmountY;
		IN.uv3.xy +=  offsetAmountY;
		
		IN.uv1.zw +=  offsetAmountYOverlay;
		IN.uv2.zw += -offsetAmountYOverlay;
		IN.uv3.zw +=  offsetAmountYOverlay;
	}
	#endif
	
	#ifdef SUBPIXEL_SHIFT_VIVE
	// do subpixel offsets
	// https://www.shadertoy.com/view/Wcd3D7
	// only the x direction is done because the y direction is already done by global offsets in the UVs
	bool outputPixelOdd = outputPixelOdd2D.x != outputPixelOdd2D.y;
	float2 offsetAmountX = uvDx * 0.5f;
	float2 offsetAmountXOverlay = uvDxOverlay * 0.5f;
	// if(frac(g_flTime)>0.5){
	// 	offsetAmountY = 100;
	// }
	if(outputPixelOdd){
		IN.uv1.xy +=  offsetAmountX;
		IN.uv3.xy += -offsetAmountX;
		
		IN.uv1.zw +=  offsetAmountXOverlay;
		IN.uv3.zw += -offsetAmountXOverlay;
	}else{
		IN.uv1.xy += -offsetAmountX;
		IN.uv3.xy +=  offsetAmountX;
		
		IN.uv1.zw += -offsetAmountXOverlay;
		IN.uv3.zw +=  offsetAmountXOverlay;
	}
	#endif
	
	#endif // NO_DISTORTION
	
	
	// if(IN.uv1.x < 0 || IN.uv1.x > 1 || IN.uv1.y < 0 || IN.uv1.y > 1 || IN.uv2.x < 0 || IN.uv2.x > 1 || IN.uv2.y < 0 || IN.uv2.y > 1 || IN.uv3.x < 0 || IN.uv3.x > 1 || IN.uv3.y < 0 || IN.uv3.y > 1){
	// 	OUT.Target0 = float4(0,0,0,1);
	// 	return OUT;
	// }
	
	#ifndef NO_DISTORTION 
	// Under some circumstances, only a section of the buffer is used for the real image. The rest is garbage.
	// Before 2.19.3, xy:center of range, zw: half size of the range
	// As of 2.19.3, xy:start of range, zw: half size of the range
	float4 textureRange = g_SceneTextureData[IN.param4].eye[g_nEye].matTexDetails._m20_m21_m22_m23;
	// New versions of SteamVR change XY to refer to the start of the texture range instead of the center.
	if(textureRange.y - textureRange.w < -0.01){
		// Make it represent the center like before.
		textureRange.xy += textureRange.zw;
	}
	#else
	float4 textureRange = 0.5;
	#endif
	
	float4 col = 1;
	#ifndef NO_DISTORTION
	[forcecase] switch (IN.param4){
		case 0:{
			col.x = sampleSceneTexture(g_tScene0, IN.uv1.xy, uvDx, uvDy, textureRange, IN, true).x;
			col.y = sampleSceneTexture(g_tScene0, IN.uv2.xy, uvDx, uvDy, textureRange, IN, true).y;
			col.z = sampleSceneTexture(g_tScene0, IN.uv3.xy, uvDx, uvDy, textureRange, IN, true).z;
			break;
		}
		case 1:{
			col.x = sampleSceneTexture(g_tScene1, IN.uv1.xy, uvDx, uvDy, textureRange, IN, true).x;
			col.y = sampleSceneTexture(g_tScene1, IN.uv2.xy, uvDx, uvDy, textureRange, IN, true).y;
			col.z = sampleSceneTexture(g_tScene1, IN.uv3.xy, uvDx, uvDy, textureRange, IN, true).z;
			break;
		}
		default:{
			col.x = sampleSceneTexture(g_tScene2, IN.uv1.xy, uvDx, uvDy, textureRange, IN, true).x;
			col.y = sampleSceneTexture(g_tScene2, IN.uv2.xy, uvDx, uvDy, textureRange, IN, true).y;
			col.z = sampleSceneTexture(g_tScene2, IN.uv3.xy, uvDx, uvDy, textureRange, IN, true).z;
		break;
	}}
	#else
	float2 uvDx = ddx(IN.uv1.xy);
	float2 uvDy = ddy(IN.uv1.xy);
	[forcecase] switch (IN.param4){
		case 0:{
			col = sampleSceneTexture(g_tScene0, IN.uv1.xy, uvDx, uvDy, textureRange, IN, true);
			break;
		}
		case 1:{
			col = sampleSceneTexture(g_tScene1, IN.uv1.xy, uvDx, uvDy, textureRange, IN, true);
			break;
		}
		default:{
			col = sampleSceneTexture(g_tScene2, IN.uv1.xy, uvDx, uvDy, textureRange, IN, true);
		break;
	}}
	#endif
	
	if(g_bSceneTextureRequiresGammaToLinearConversion != 0){
		// gamma to linear conversion
		col.rgb = pow(col.rgb, 2.2); 
	}
	
	#ifndef NO_DISTORTION 
	// clip the edges of the texture as sometimes the UVs only cover a section of a larger texture
	float2 redInRange = abs(IN.uv1.xy - textureRange.xy) <= textureRange.zw ? 1 : 0;
	float2 greenInRange = abs(IN.uv2.xy - textureRange.xy) <= textureRange.zw ? 1 : 0;
	float2 blueInRange = abs(IN.uv3.xy - textureRange.xy) <= textureRange.zw ? 1 : 0;
	float3 inRangeMultiplier = float3(redInRange.x * redInRange.y, greenInRange.x * greenInRange.y, blueInRange.x * blueInRange.y);
	col.rgb = col.rgb * inRangeMultiplier;
	inRangeMultiplier = 1 - inRangeMultiplier;
	#endif
	
	
	#ifndef NO_LAYER
 	// sample and combine existing overlay
	#ifdef NO_OVERLAY_FILTER
	float2 layerRA = sampleSceneTextureBasic(g_tLayer, IN.uv1.zw, uvDxOverlay, uvDyOverlay).ra;
 	float2 layerGA = sampleSceneTextureBasic(g_tLayer, IN.uv2.zw, uvDxOverlay, uvDyOverlay).ga;
 	float2 layerBA = sampleSceneTextureBasic(g_tLayer, IN.uv3.zw, uvDxOverlay, uvDyOverlay).ba;
	#else
 	float2 layerRA = sampleSceneTexture(g_tLayer, IN.uv1.zw, uvDxOverlay, uvDyOverlay, (float4)0.5, IN, false).ra;
 	float2 layerGA = sampleSceneTexture(g_tLayer, IN.uv2.zw, uvDxOverlay, uvDyOverlay, (float4)0.5, IN, false).ga;
 	float2 layerBA = sampleSceneTexture(g_tLayer, IN.uv3.zw, uvDxOverlay, uvDyOverlay, (float4)0.5, IN, false).ba;
	#endif
	float3 layerColors = float3(layerRA.x, layerGA.x, layerBA.x);
	float3 layerAlphas = float3(layerRA.y, layerGA.y, layerBA.y);
	// layerAlphas = layerRA.x > 0;
	
	// col.r = lerp(col.r, layerRA.x, layerRA.y);
	// col.g = lerp(col.g, layerGA.x, layerGA.y);
	// col.b = lerp(col.b, layerBA.x, layerBA.y);
	// alpha might be premultiplied
	// col.r = col.r * (1 - layerRA.y) + layerRA.x;
	// col.g = col.g * (1 - layerGA.y) + layerGA.x;
	// col.b = col.b * (1 - layerBA.y) + layerBA.x;
	col.rgb = col.rgb * (1 - layerAlphas) + layerColors;
	#endif
	
	#ifndef NO_DISTORTION 
	#ifndef NO_LAYER
	// make the color very black if there is no overlay and it is outside the uv range
	// this prevents effects from brightening up the outside of the texture.
	col.rgb += layerAlphas > 0 ? 0 : -1000 * inRangeMultiplier;
	#else
	col.rgb += -1000 * inRangeMultiplier;
	#endif
	#endif
	
	// contrast before gamma
	#ifdef CONTRAST_LINEAR
	#ifdef CONTRAST_MULTIPLIER
	col.rgb *= CONTRAST_MULTIPLIER;
	#endif
	#ifdef CONTRAST_OFFSET
	col.rgb += CONTRAST_OFFSET;
	#endif
	#endif
	
	#ifdef CONTRAST_PER_EYE_LINEAR
	if(g_nEye == 0){
		#ifdef CONTRAST_MULTIPLIER_LEFT
		col.rgb *= CONTRAST_MULTIPLIER_LEFT;
		#endif
		#ifdef CONTRAST_OFFSET_LEFT
		col.rgb += CONTRAST_OFFSET_LEFT;
		#endif
	}else{
		#ifdef CONTRAST_MULTIPLIER_RIGHT
		col.rgb *= CONTRAST_MULTIPLIER_RIGHT;
		#endif
		#ifdef CONTRAST_OFFSET_RIGHT
		col.rgb += CONTRAST_OFFSET_RIGHT;
		#endif
	}
	#endif
	
	// color multiplier
	col *= g_vColorPrescaleLinear;
	
	// tint multiplier
	#ifdef COLOR_MULTIPLIER
		col.rgb *= float3(COLOR_MULTIPLIER);
	#endif
	
	#ifdef LENS_COLOR_CORRECTION
	// correct for warmer colored center of the lens on the MeganeX
	#ifdef OUTPUT_RESOLUTION_X
	// distance from 0 to silghtly above 1 from the display not being square
	float2 scaledUV = (float2(outputPixel.x % OUTPUT_RESOLUTION_X, outputPixel.y) / float2(OUTPUT_RESOLUTION_X, OUTPUT_RESOLUTION_Y) - 0.5);
	scaledUV.y *= (float)OUTPUT_RESOLUTION_Y / (float)OUTPUT_RESOLUTION_X; // make it square
	float distanceFromCenter = length(scaledUV) * 2;
	#else
	// fallback to this if the resolution is not defined, but this scales with FOV
	#ifdef NO_LAYER
	float distanceFromCenter = length(IN.uv1.xy - 0.5) * 2;
	#else
	float distanceFromCenter = length(IN.uv1.zw - 0.5) * 2;
	#endif
	#endif
	#ifdef MEGANEX8K
	// try 1
	// col.b *= 1 - min(pow(distanceFromCenter, 2), 0.15) * 1.5;
	// col.rg *= 0.9;
	// try 2
	// col.rg *= 0.9 + min(pow(distanceFromCenter, 2), 0.15) * 1.5;
	// try 3
	float scaledDistanceFromCenter = distanceFromCenter * 0.37;
	float sideAmount = min(scaledDistanceFromCenter * scaledDistanceFromCenter, 0.1);
	col.rg *= 0.9 + sideAmount * 0.75;
	col.b *= 1 - sideAmount * 0.5;
	// col = distanceFromCenter;
	// col = distanceFromCenter > 0.5 ? 1 : 0;
	// float fadeInPoint = 0.5;
	// float fadeOutPoint = 0.9;
	// float fadeCenterPoint = (fadeInPoint + fadeOutPoint) / 2;
	// col.rgb *= 1 - lerp(pow(smoothstep(fadeInPoint, fadeOutPoint, distanceFromCenter), 3), pow(smoothstep(fadeInPoint, fadeOutPoint, distanceFromCenter), 0.2), smoothstep((fadeInPoint - fadeCenterPoint) * 0.7 + fadeCenterPoint, (fadeOutPoint - fadeCenterPoint) * 0.7 + fadeCenterPoint, distanceFromCenter));
	#endif
	#ifdef DREAMAIR
	float scaledDistanceFromCenter = max(0, distanceFromCenter * 0.5 - 0.15);
	float sideAmount = min(scaledDistanceFromCenter * scaledDistanceFromCenter, 0.08);
	col.r *= 1 - sideAmount * 2.0;
	col.g *= 1 - sideAmount * 0.3;
	#endif
	#ifdef DREAMAIRSE
	float scaledDistanceFromCenter = max(0, distanceFromCenter * 0.5 - 0.15);
	float sideAmount = min(scaledDistanceFromCenter * scaledDistanceFromCenter, 0.1);
	col.g *= 1 - sideAmount * 2.0;
	#endif
	#endif
	
	// gamma is not done if this is not a layer shader
	#ifndef NO_LAYER
	// srgb has a small linear section at the beginning that decreases the resolution of black colors
	float3 linearColor = col.rgb;
	bool3 cutoff = linearColor > 0.0031308;
	float3 linearSection = linearColor * 12.92;
	float3 gammaSection = pow(linearColor, 1.0 / 2.4) * 1.055 - 0.055;
	col.rgb = lerp(linearSection, gammaSection, cutoff);
	#endif
	
	// allow GAMMA to modify the srgb curve
	#ifdef GAMMA
	col.rgb *= pow(col.rgb, 1.0 / GAMMA - 1.0 / 2.2);
	#endif
	
	
	
	
	// contrast after gamma
	#ifndef CONTRAST_LINEAR
	#ifdef CONTRAST_MULTIPLIER
	col.rgb *= CONTRAST_MULTIPLIER;
	#endif
	#ifdef CONTRAST_OFFSET
	col.rgb += CONTRAST_OFFSET;
	#endif
	#endif
	
	#ifndef CONTRAST_PER_EYE_LINEAR
	if(g_nEye == 0){
		#ifdef CONTRAST_MULTIPLIER_LEFT
		col.rgb *= CONTRAST_MULTIPLIER_LEFT;
		#endif
		#ifdef CONTRAST_OFFSET_LEFT
		col.rgb += CONTRAST_OFFSET_LEFT;
		#endif
	}else{
		#ifdef CONTRAST_MULTIPLIER_RIGHT
		col.rgb *= CONTRAST_MULTIPLIER_RIGHT;
		#endif
		#ifdef CONTRAST_OFFSET_RIGHT
		col.rgb += CONTRAST_OFFSET_RIGHT;
		#endif
	}
	#endif
	
	// luminance-based soft clipping for highlights
	#ifdef SOFT_CLIP
	float luminance = dot(max(col.rgb, 0.0), float3(0.2126, 0.7152, 0.0722));
	float clippedLuminance = luminance;
	if (luminance > SOFT_CLIP_POINT){
		clippedLuminance = SOFT_CLIP_POINT
			+ (1.0 - SOFT_CLIP_POINT)
			* (1.0 - exp(
				-(luminance - SOFT_CLIP_POINT)
				/ (1.0 - SOFT_CLIP_POINT)
			));
	}
	if (luminance > 0.00001){
		// preserve color ratios
		float3 sofClippedRGB = col.rgb * (clippedLuminance / luminance);
		// pre-clip colors that values above 1 can be blended
		float3 hardClipedRGB = min(col.rgb, float3(1,1,1));
		col.rgb = lerp(hardClipedRGB, sofClippedRGB, SOFT_CLIP_STRENGTH);
	}
	#endif
	
	#ifdef MURA_CORRECTION
	#ifndef DISABLE_MURA_CORRECTION
	if(g_bMCEnabled != 0){
		float muraOffset = (g_tMC.SampleLevel(g_sScene, IN.Position.xy * g_vMCInvSize, float(0)).x + g_flMCOffset) * g_flMCScale;
		// this is my own tweak to make the correction better in dark scenes
		// col.rgb += muraOffset * sqrt(col.rgb);
		// I think this is what the default is
		col.g += muraOffset;
	}
	// TODO: ghost correction
	#endif
	#endif
	
	#ifndef DISABLE_BLACK_LEVELS
	// does not crunch blacks
	// col.rgb = lerp(max(0, col.rgb), 1, g_flBlackLevel);
	// this is how it is in the default shader but it crushes blacks
	col.rgb = max(col.rgb, g_flBlackLevel);
	#endif
	
	#ifndef NO_DISTORTION
	#ifdef DITHER_10BIT
	// dithers a 10 bit input to be displayed on a 8 bit panel temporally over 4 frames and spatially over 4 pixels
	// this is also known as Frame Rate Control (FRC)
	uint pixelId = outputPixelOdd2D.x + outputPixelOdd2D.y * 2;
	uint frameId = g_SceneTextureData[IN.param4].nVsyncId + 1; // +1 because 1 and 3 are the least intrusive and it may not increment without a game running
	// frameId = 1;
	pixelId = (pixelId + frameId) % 4;
	// pixelId = 0;
	col.rgb = floor(col.rgb * 255 + pixelId / 4.0) / 255;
	#endif
	#endif
	
	#ifdef AFTER_TEST
	#include "../distort_ps_layered_after_test.hlsl"
	#endif
	
	
	#ifdef MEGANEX8K
	// mitigate banding on the BOE panels at the edge of the color space
	float maxSubpixel = max(col.r, max(col.g, col.b));
	float3 minSubpixels = min(maxSubpixel * 0.2, float3(0.04, 0.03, 0.02));
	col.rgb = max(col.rgb, minSubpixels);
	#endif
	
	// set sub-pixels outside of uvs to zero to prevent fringing on the edges
	// float2 uv = IN.uv1.zw;
	// if(uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0){
	// 	col.r = 0;
	// }
	// uv = IN.uv2.zw;
	// if(uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0){
	// 	col.g = 0;
	// }
	// uv = IN.uv3.zw;
	// if(uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0){
	// 	col.b = 0;
	// }
	
	// odd pixels
	// col.rgb = outputPixelOdd ? 0.5 : 0.2;
	// checkerboard pattern
	// col.rgb = outputPixelOdd2D.x != outputPixelOdd2D.y ? 0.9 : 0.1; 
	// blocks of 20 pixels
	// col.rg = float2(int2(IN.Position.xy) % 20) / 20.0;
	
	// eye-patch
	// if(g_nEye == 1){col = 0;}
		
	
	OUT.Target0 = col;
	
	return OUT;
}


