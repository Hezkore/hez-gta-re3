#pragma once

#include "AnimBlendList.h"


struct AnimBlendFrameData
{
	enum {
		IGNORE_ROTATION = 2,
		IGNORE_TRANSLATION = 4,
		VELOCITY_EXTRACTION = 8,
		VELOCITY_EXTRACTION_3D = 0x10,
	};

	uint8 flag;
	RwV3d resetPos;
#ifdef PED_SKIN
	union {
		RwFrame *frame;
		RpHAnimStdInterpFrame *hanimFrame;
	};
	int32 nodeID;
#else
	RwFrame *frame;
#endif
};
#ifndef PED_SKIN
VALIDATE_SIZE(AnimBlendFrameData, 0x14);
#endif


class CAnimBlendClumpData
{
public:
	CAnimBlendLink link;
	int32 numFrames;
#ifdef PED_SKIN
	int32 modelNumber;	// doesn't seem to be used
#endif
	union {
		CVector2D *velocity2d;
		CVector *velocity3d;
	};
	// order of frames is determined by RW hierarchy
	AnimBlendFrameData *frames;
	// the bones at the end of the previous logical frame and the real current ones, kept
	// while the drawn ones are put between the two, see RpAnimBlendClumpInterpolateFrames().
	// a skinned clump animates the interp frames of its hierarchy, any other the matrices
	// of its RwFrames
	bool prevMatricesValid;
	bool matricesInterpolated;
	RwMatrix *prevMatrices;
	RwMatrix *realMatrices;
#ifdef PED_SKIN
	bool skinned;
	RpHAnimStdInterpFrame *prevFrames;
	RpHAnimStdInterpFrame *realFrames;
#endif

	CAnimBlendClumpData(void);
	~CAnimBlendClumpData(void);
	void SetNumberOfFrames(int n);
#ifdef PED_SKIN
	void SetNumberOfBones(int n) { SetNumberOfFrames(n); }
#endif
	void ForAllFrames(void (*cb)(AnimBlendFrameData*, void*), void *arg);
	void AllocInterpolationMatrices(bool isSkinned);
	void FreeInterpolationMatrices(void);
};
#ifndef PED_SKIN
VALIDATE_SIZE(CAnimBlendClumpData, 0x14);
#endif
