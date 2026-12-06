#define WITHD3D
#include "common.h"

#ifdef EXTENDED_COLOURFILTER

#include "RwHelper.h"
#include "Timer.h"
#include "trail.h"

// what a logical frame may keep of the trail at most, as 8 bits did, so a tint that
// brightens the picture cannot grow it to white for good
static const float MAX_TRAIL_KEEP = 254.0f/255.0f;
static const float aQuadCorners[4][2] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f } };
static RwImVertexIndex Index[6] = { 0, 1, 2, 0, 2, 3 };
// the shaders' u_trail array, in trail_PS.hlsl from constant register 10. One array
// takes one of the few uniform slots librw has
enum { TRAIL_KEEP, TRAIL_KEEP2, TRAIL_PASS, TRAIL_WHITE, TRAIL_SHIFT, NUM_TRAIL_CONSTANTS };
enum { TRAIL_FIRST_REGISTER = 10 };

RwRaster *CTrail::pFrame;
rw::Texture *CTrail::pBuffers[2];
int32 CTrail::nShown;
rw::Camera *CTrail::pCamera;
RwIm2DVertex CTrail::Quad[4];
bool CTrail::bHasTrail;
uint32 CTrail::nTrailFrame;

#ifdef RW_D3D9
static void *trail_PS;
#endif
#ifdef RW_OPENGL
static int32 u_trail;
static rw::gl3::Shader *trailShader;
#endif

// the trail with its share keep over the new frame
CTrailMap
CTrailMap::Plain(float keep)
{
	CTrailMap map;
	for(int i = 0; i < 3; i++){
		map.keep[i] = keep;
		map.keep2[i] = 0.0f;
		map.pass[i] = 1.0f - keep;
		map.white[i] = 0.0f;
	}
	return map;
}

// the new frame alone, which leaves a map unchanged in Then
CTrailMap
CTrailMap::Fresh(void)
{
	return Plain(0.0f);
}

// the trail tinted by the colour, with alpha a over the new frame
CTrailMap
CTrailMap::Tinted(int32 r, int32 g, int32 b, int32 a)
{
	CTrailMap map;
	float alpha = a/255.0f;
	int32 colour[3] = { r, g, b };
	for(int i = 0; i < 3; i++){
		map.keep[i] = alpha*colour[i]/255.0f;
		map.keep2[i] = 0.0f;
		map.pass[i] = 1.0f - alpha;
		map.white[i] = 0.0f;
	}
	return map;
}

// The map for length logical frames. The trail keeps total^length, total being both
// keeps, split between them as before, and the frame and the white get
// (1-total^length)/(1-total) of theirs, the sum of what each part of the time gives
// them. That way the trail fades at the same rate at any frame rate.
CTrailMap
CTrailMap::Raised(float length) const
{
	CTrailMap map;
	for(int i = 0; i < 3; i++){
		float total = keep[i] + keep2[i];
		float kept = Pow(total, length);
		map.keep[i] = total > 0.0f ? kept*keep[i]/total : 0.0f;
		map.keep2[i] = kept - map.keep[i];
		float part = total < 1.0f ? (1.0f - kept)/(1.0f - total) : length;
		map.pass[i] = pass[i]*part;
		map.white[i] = white[i]*part;
	}
	return map;
}

// this map, then next drawn over its result with the same trail under both
CTrailMap
CTrailMap::Then(const CTrailMap &next) const
{
	CTrailMap map;
	for(int i = 0; i < 3; i++){
		map.keep[i] = next.pass[i]*keep[i] + next.keep[i];
		map.keep2[i] = next.pass[i]*keep2[i] + next.keep2[i];
		map.pass[i] = next.pass[i]*pass[i];
		map.white[i] = next.pass[i]*white[i] + next.white[i];
	}
	return map;
}

// The map for a rendered frame of length logical frames, where the shifted copy still
// moves its whole shift. A short frame gives the copy that part of its share and leaves
// the rest in place, so the copy moves as far in a logical frame at any frame rate
CTrailMap
CTrailMap::Stepped(float length) const
{
	CTrailMap map = *this;
	float part = Min(length, 1.0f);
	for(int i = 0; i < 3; i++){
		map.keep2[i] = keep2[i]*part;
		map.keep[i] = keep[i] + keep2[i] - map.keep2[i];
	}
	return map;
}

CTrailMap
CTrailMap::Capped(void) const
{
	CTrailMap map = *this;
	for(int i = 0; i < 3; i++){
		float total = keep[i] + keep2[i];
		if(total > MAX_TRAIL_KEEP){
			map.keep[i] *= MAX_TRAIL_KEEP/total;
			map.keep2[i] *= MAX_TRAIL_KEEP/total;
		}
	}
	return map;
}

void
CTrail::InitOnce(void)
{
#ifdef RW_OPENGL
	// set with glUniform4fv, so librw must not flush values of its own over it
	u_trail = rw::gl3::registerUniform("u_trail");
#endif
}

// 16 bits a channel, or 8 on a card that cannot draw to that
rw::Texture*
CTrail::CreateBuffer(int32 width, int32 height)
{
	rw::Raster *raster = rw::Raster::create(width, height, 0, rw::Raster::CAMERATEXTURE | rw::Raster::C16161616);
	if(raster == nil)
		raster = rw::Raster::create(width, height, 0, rw::Raster::CAMERATEXTURE);
	if(raster == nil)
		return nil;
	rw::Texture *buffer = rw::Texture::create(raster);
	buffer->setFilter(rw::Texture::LINEAR);
	buffer->setAddressU(rw::Texture::CLAMP);
	buffer->setAddressV(rw::Texture::CLAMP);
	return buffer;
}

// one quad covers the screen and the trail buffers, which are the same size
void
CTrail::SetQuad(RwCamera *cam, int32 width, int32 height)
{
	float zero = RwRasterGetDepth(RwCameraGetRaster(cam)) == 16 ? HALFPX : -HALFPX;
	float nearPlane = RwCameraGetNearClipPlane(cam);
	for(int i = 0; i < 4; i++){
		RwIm2DVertexSetScreenX(&Quad[i], zero + aQuadCorners[i][0]*width);
		RwIm2DVertexSetScreenY(&Quad[i], zero + aQuadCorners[i][1]*height);
		RwIm2DVertexSetScreenZ(&Quad[i], RwIm2DGetNearScreenZ());
		RwIm2DVertexSetCameraZ(&Quad[i], nearPlane);
		RwIm2DVertexSetRecipCameraZ(&Quad[i], 1.0f/nearPlane);
		RwIm2DVertexSetU(&Quad[i], aQuadCorners[i][0], 1.0f/nearPlane);
		RwIm2DVertexSetV(&Quad[i], aQuadCorners[i][1], 1.0f/nearPlane);
		RwIm2DVertexSetIntRGBA(&Quad[i], 255, 255, 255, 255);
	}
}

void
CTrail::Open(RwCamera *cam)
{
	Close();

	int32 width = RwRasterGetWidth(RwCameraGetRaster(cam));
	int32 height = RwRasterGetHeight(RwCameraGetRaster(cam));
	pFrame = RwRasterCreate(width, height, 0, rwRASTERTYPECAMERATEXTURE);
	pBuffers[0] = CreateBuffer(width, height);
	pBuffers[1] = CreateBuffer(width, height);
	rw::Frame *frame = rw::Frame::create();
	if(pFrame == nil || pBuffers[0] == nil || pBuffers[1] == nil || frame == nil){
		if(frame)
			frame->destroy();
		Close();
		return;
	}
	pCamera = rw::Camera::create();
	pCamera->setFrame(frame);
	pCamera->setNearPlane(RwCameraGetNearClipPlane(cam));
	pCamera->setFarPlane(RwCameraGetFarClipPlane(cam));
	SetQuad(cam, width, height);
	bHasTrail = false;
	bool is16Bit = (pBuffers[0]->raster->format & 0xF00) == rw::Raster::C16161616;
	debug("motion blur trail in %d bits a channel\n", is16Bit ? 16 : 8);

#ifdef RW_D3D9
#include "shaders/obj/trail_PS.inc"
	trail_PS = rw::d3d::createPixelShader(trail_PS_cso);
#endif
#ifdef RW_OPENGL
	{
	using namespace rw::gl3;
#include "shaders/obj/im2d_vert.inc"
#include "shaders/obj/trail_frag.inc"
	const char *vs[] = { shaderDecl, header_vert_src, im2d_vert_src, nil };
	const char *fs[] = { shaderDecl, header_frag_src, trail_frag_src, nil };
	trailShader = Shader::create(vs, fs);
	assert(trailShader);
	}
#endif
}

void
CTrail::Close(void)
{
	if(pCamera){
		rw::Frame *frame = pCamera->getFrame();
		pCamera->setFrame(nil);
		frame->destroy();
		// the buffers belong to their textures
		pCamera->frameBuffer = nil;
		pCamera->destroy();
		pCamera = nil;
	}
	for(int i = 0; i < 2; i++)
		if(pBuffers[i]){
			pBuffers[i]->destroy();
			pBuffers[i] = nil;
		}
	if(pFrame){
		RwRasterDestroy(pFrame);
		pFrame = nil;
	}
#ifdef RW_D3D9
	if(trail_PS){
		rw::d3d::destroyPixelShader(trail_PS);
		trail_PS = nil;
	}
#endif
#ifdef RW_OPENGL
	if(trailShader){
		trailShader->destroy();
		trailShader = nil;
	}
#endif
}

void
CTrail::TakeFrame(RwCamera *cam)
{
	RwRasterPushContext(pFrame);
	RwRasterRenderFast(RwCameraGetRaster(cam), 0, 0);
	RwRasterPopContext();
}

// The next trail, from the one shown and the new frame, is drawn into the other buffer,
// with its own camera, as the scene camera cannot draw into a texture. shift is in
// pixels.
void
CTrail::DrawTrail(RwCamera *cam, const CTrailMap &map, float shift)
{
	rw::Raster *target = pBuffers[1 - nShown]->raster;
	float constants[NUM_TRAIL_CONSTANTS][4] = {};
	for(int i = 0; i < 3; i++){
		constants[TRAIL_KEEP][i] = map.keep[i];
		constants[TRAIL_KEEP2][i] = map.keep2[i];
		constants[TRAIL_PASS][i] = map.pass[i];
		constants[TRAIL_WHITE][i] = map.white[i];
	}
	constants[TRAIL_SHIFT][0] = shift/target->width;
	constants[TRAIL_SHIFT][1] = shift/target->height;

	RwCameraEndUpdate(cam);
	pCamera->frameBuffer = target;
	pCamera->beginUpdate();

	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pFrame);
#ifdef RW_D3D9
	rw::d3d::setTexture(1, pBuffers[nShown]);
	rw::d3d::d3ddevice->SetPixelShaderConstantF(TRAIL_FIRST_REGISTER, constants[0], NUM_TRAIL_CONSTANTS);
	rw::d3d::im2dOverridePS = trail_PS;
#endif
#ifdef RW_OPENGL
	rw::gl3::setTexture(1, pBuffers[nShown]);
	rw::gl3::im2dOverrideShader = trailShader;
	trailShader->use();
	glUniform4fv(trailShader->uniformLocations[u_trail], NUM_TRAIL_CONSTANTS, constants[0]);
#endif
	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Quad, 4, Index, 6);
#ifdef RW_D3D9
	rw::d3d::im2dOverridePS = nil;
	rw::d3d::setTexture(1, nil);
#endif
#ifdef RW_OPENGL
	rw::gl3::im2dOverrideShader = nil;
	rw::gl3::setTexture(1, nil);
#endif

	pCamera->endUpdate();
	RwCameraBeginUpdate(cam);
	nShown = 1 - nShown;
}

void
CTrail::ShowTrail(void)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pBuffers[nShown]->raster);
	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Quad, 4, Index, 6);
}

// Draws the trail over the new frame on the screen. map and shift, in pixels, are for
// one logical frame, and the trail is drawn for the length of this rendered frame. The
// shifted copy only moves whole pixels, since part of a pixel blends its neighbours, and
// in a trail that feeds itself that blurs the picture more with every rendered frame.
// A trail that missed the last frame, for any reason, starts again from this one,
// instead of fading in old pictures.
void
CTrail::Render(RwCamera *cam, const CTrailMap &map, float shift)
{
	uint32 frame = CTimer::GetRenderFrameCounter();
	bool isFresh = bHasTrail && frame == nTrailFrame + 1;
	float length = CTimer::GetRenderFrameLength();
	CTrailMap frameMap = isFresh ? map.Capped().Raised(length).Stepped(length) : CTrailMap::Fresh();
	TakeFrame(cam);
	DrawTrail(cam, frameMap, Floor(shift + 0.5f));
	ShowTrail();
	bHasTrail = true;
	nTrailFrame = frame;
}

#endif
