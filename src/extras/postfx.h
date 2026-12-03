#pragma once

#ifdef EXTENDED_COLOURFILTER

struct CTrailMap;

class CPostFX
{
public:
	enum {
		MBLUR_OFF,
		MBLUR_FAINT,
		MBLUR_STRONG
	};
	enum {
		DROPLETS_OFF,
		DROPLETS_XBOX	// the round Neo lens drops
	};
	enum {
		POSTFX_OFF,
		POSTFX_SIMPLE,
		POSTFX_NORMAL,
		POSTFX_MOBILE
	};
	static RwRaster *pFrontBuffer;
	static RwRaster *pBackBuffer;
	static bool bJustInitialised;
	static int EffectSwitch;
	static int8 MotionBlur;	// MBLUR_OFF, MBLUR_FAINT or MBLUR_STRONG
	static float Intensity;
	static int8 Droplets;	// DROPLETS_OFF or DROPLETS_XBOX
	static const int8 DefaultDroplets = DROPLETS_XBOX;

	static void InitOnce(void);
	static void Open(RwCamera *cam);
	static void Close(void);
	static CTrailMap GetOverlayTrail(int32 r, int32 g, int32 b, int32 a);
	static CTrailMap GetPlainTrail(int32 r, int32 g, int32 b, int32 a);
	static void RenderOverlaySimple(RwCamera *cam, int32 r, int32 g, int32 b, int32 a);
	static void RenderOverlaySniper(RwCamera *cam, int32 r, int32 g, int32 b, int32 a);
	static void RenderOverlayShader(RwCamera *cam, int32 r, int32 g, int32 b, int32 a);
	static CTrailMap GetMotionBlurTrail(uint32 blur);
	static bool IsTrailOn(void);
	static bool GetTrail(int32 type, int32 r, int32 g, int32 b, int32 a, uint32 bluralpha, CTrailMap *trail);
	static void Render(RwCamera *cam, uint32 red, uint32 green, uint32 blue, uint32 blur, int32 type, uint32 bluralpha);
	static bool NeedBackBuffer(void);
	static bool NeedFrontBuffer(int32 type);
	static void GetBackBuffer(RwCamera *cam);
	static bool UseBlurColours(void) { return EffectSwitch != POSTFX_SIMPLE; }
};

#endif
