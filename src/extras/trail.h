#pragma once

#ifdef EXTENDED_COLOURFILTER

// What one logical frame of motion blur makes of the picture, per channel:
// next = keep*trail + keep2*shifted trail + pass*frame + white, the trail being the
// picture shown so far, the shifted trail a copy of it moved down and to the right, and
// the frame the new one
struct CTrailMap
{
	float keep[3];
	float keep2[3];
	float pass[3];
	float white[3];

	static CTrailMap Fresh(void);
	static CTrailMap Plain(float keep);
	static CTrailMap Tinted(int32 r, int32 g, int32 b, int32 a);
	CTrailMap Raised(float length) const;
	CTrailMap Stepped(float length) const;
	CTrailMap Then(const CTrailMap &next) const;
	CTrailMap Capped(void) const;
};

// The motion blur trail, kept in 16 bits a channel where the card can. At a high
// frame rate each frame keeps nearly all of the last one, which 8 bits cannot fade.
class CTrail
{
	static RwRaster *pFrame;
	static rw::Texture *pBuffers[2];
	static int32 nShown;
	static rw::Camera *pCamera;
	static RwIm2DVertex Quad[4];
	static bool bHasTrail;
	static uint32 nTrailFrame;	// the frame bHasTrail was drawn in

	static rw::Texture *CreateBuffer(int32 width, int32 height);
	static void SetQuad(RwCamera *cam, int32 width, int32 height);
	static void TakeFrame(RwCamera *cam);
	static void DrawTrail(RwCamera *cam, const CTrailMap &map, float shift);
	static void ShowTrail(void);
public:
	static void InitOnce(void);
	static void Open(RwCamera *cam);
	static void Close(void);
	static bool IsOpen(void) { return pCamera != nil; }
	static void Render(RwCamera *cam, const CTrailMap &map, float shift);
};

#endif
