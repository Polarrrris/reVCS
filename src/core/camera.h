// CCam, CCamera. Offsets in comments; the order of the members is that of Vice City, except where the code shows otherwise
#pragma once
#include "entity.h"
#include "mblur.h"
#include "vehicle.h"
class CPed;
class CGarage;
struct CRunningVector;
enum EFrontResolve { EFrontResolve_0, EFrontResolve_1, EFrontResolve_2 };	// numbers only

enum
{
	NUMBER_OF_VECTORS_FOR_AVERAGE = 2,
	MAX_NUM_OF_SPLINETYPES = 4
};

enum
{
	CAM_ZOOM_1STPRS,
	CAM_ZOOM_1,
	CAM_ZOOM_2,
	CAM_ZOOM_3,
	CAM_ZOOM_TOPDOWN,
	CAM_ZOOM_CINEMATIC
};

class CCam	// 0x270
{
public:
	enum
	{
		MODE_NONE = 0,
		MODE_TOPDOWN,
		MODE_GTACLASSIC,
		MODE_BEHINDCAR,
		MODE_FOLLOWPED,
		MODE_AIMING,
		MODE_DEBUG,
		MODE_SNIPER,
		MODE_ROCKETLAUNCHER,
		MODE_MODELVIEW,
		MODE_BILL,
		MODE_SYPHON,
		MODE_CIRCLE,
		MODE_CHEESYZOOM,
		MODE_WHEELCAM,
		MODE_FIXED,
		MODE_1STPERSON,
		MODE_FLYBY,
		MODE_CAM_ON_A_STRING,
		MODE_REACTION,
		MODE_FOLLOW_PED_WITH_BIND,
		MODE_CHRIS,
		MODE_BEHINDBOAT,
		MODE_PLAYER_FALLEN_WATER,
		MODE_CAM_ON_TRAIN_ROOF,
		MODE_CAM_RUNNING_SIDE_TRAIN,
		MODE_BLOOD_ON_THE_TRACKS,
		MODE_IM_THE_PASSENGER_WOOWOO,
		MODE_SYPHON_CRIM_IN_FRONT,
		MODE_PED_DEAD_BABY,
		MODE_PILLOWS_PAPS,
		MODE_LOOK_AT_CARS,
		MODE_ARRESTCAM_ONE,
		MODE_ARRESTCAM_TWO,
		MODE_M16_1STPERSON,
		MODE_SPECIAL_FIXED_FOR_SYPHON,
		MODE_FIGHT_CAM,
		MODE_TOP_DOWN_PED,
		MODE_LIGHTHOUSE,
		MODE_SNIPER_RUNABOUT,
		MODE_ROCKETLAUNCHER_RUNABOUT,
		MODE_1STPERSON_RUNABOUT,
		MODE_M16_1STPERSON_RUNABOUT,
		MODE_FIGHT_CAM_RUNABOUT,
		MODE_EDITOR,
		MODE_HELICANNON_1STPERSON,
		MODE_CAMERA,	// 0x2E
		MODE_47,
		MODE_DW_HELI_CHASE,	// 0x30, the film cameras; names as in San Andreas (same order there)
		MODE_DW_CAM_MAN,
		MODE_DW_BIRDY,
		MODE_DW_PLANE_SPOTTER,
		MODE_DW_DOG_FIGHT,
		MODE_DW_FISH,
		MODE_DW_PLANECAM1,
		MODE_DW_PLANECAM2,
		MODE_DW_PLANECAM3
	};
	int16 Mode;				// 0x0
	float Distance;				// 0x4
	CVector Front;				// 0x10
	CVector Source;				// 0x20
	CVector m_vecAimTarget;			// 0x30 point that Process_AimWeapon looks at, follows the player with a delay, name ours
	bool m_bResetAimTarget;			// 0x40 no delay in the next frame, name ours
	CVector SourceBeforeLookBehind;		// 0x50
	CVector Up;				// 0x60
	CEntity *CamTargetEntity;		// 0x70
	int32 DirectionWasLooking;		// 0x74
	float Alpha;				// 0x78
	float Beta;				// 0x7C
	float m_fScriptFOV;			// 0x80 replaces FOV when not 0, name ours
	bool LookingBehind;			// 0x84
	bool LookingLeft;			// 0x88
	bool LookingRight;			// 0x8C
	CVector m_vecLastFreeSource;		// 0x90
	bool m_bCamLookingAtVector;		// 0xA0
	bool m_bCollisionChecksOn;		// 0xA4
	bool m_bFixingBeta;			// 0xA8
	bool ResetStatics;			// 0xAC
	bool Rotating;				// 0xB0
	uint32 m_uiFinishTime;			// 0xB4
	int32 m_iDoCollisionCheckEveryNumOfFrames;	// 0xB8
	int32 m_iFrameNumWereAt;		// 0xBC
	int32 m_iRunningVectorArrayPos;		// 0xC0
	int32 m_iRunningVectorCounter;		// 0xC4
	float f_max_role_angle;			// 0xC8
	float f_Roll;				// 0xCC
	float f_rollSpeed;			// 0xD0
	float m_fSyphonModeTargetZOffSet;	// 0xD4
	float m_fAlphaSpeedOverOneFrame;	// 0xD8
	float m_fBetaSpeedOverOneFrame;		// 0xDC
	float m_fBufferedTargetOrientation;	// 0xE0
	float m_fBufferedTargetOrientationSpeed;	// 0xE4
	float m_fCamBufferedHeight;		// 0xE8
	float m_fCamBufferedHeightSpeed;	// 0xEC
	float m_fCloseInPedHeightOffset;	// 0xF0
	float m_fCloseInPedHeightOffsetSpeed;	// 0xF4
	float m_fCloseInCarHeightOffset;	// 0xF8
	float m_fCloseInCarHeightOffsetSpeed;	// 0xFC
	float m_fDimensionOfHighestNearCar;	// 0x100
	float m_fFovSpeedOverOneFrame;		// 0x104
	float m_fPedBetweenCameraHeightOffset;	// 0x108
	float m_fRealGroundDist;		// 0x10C
	float m_fTargetBeta;			// 0x110
	float m_fTimeElapsedFloat;		// 0x114
	float m_fTilt;				// 0x118
	float m_fTiltSpeed;			// 0x11C
	float m_fTransitionBeta;		// 0x120
	float m_fTrueBeta;			// 0x124
	float m_fTrueAlpha;			// 0x128
	float m_fInitialPlayerOrientation;	// 0x12C
	float AlphaSpeed;			// 0x130
	float FOV;				// 0x134
	float m_fDistMultiplier;		// 0x138 from FOV at the end of Process, name ours
	float FOVSpeed;				// 0x13C
	float BetaSpeed;			// 0x140
	float CA_MIN_DISTANCE;			// 0x144
	float CA_MAX_DISTANCE;			// 0x148
	float SpeedVar;				// 0x14C
	float m_fTargetZoomOneZExtra;		// 0x150
	float m_fTargetZoomTwoZExtra;		// 0x154
	float m_fTargetZoomThreeZExtra;		// 0x158
	float m_fMinRealGroundDist;		// 0x15C
	float m_fTargetCloseInDist;		// 0x160
	CVector m_cvecSourceSpeedOverOneFrame;	// 0x170
	CVector m_cvecTargetSpeedOverOneFrame;	// 0x180
	CVector m_cvecUpOverOneFrame;		// 0x190
	CVector m_cvecTargetCoorsForFudgeInter;	// 0x1A0
	CVector m_cvecCamFixedModeVector;	// 0x1B0
	CVector m_cvecCamFixedModeSource;	// 0x1C0
	CVector m_cvecCamFixedModeUpOffSet;	// 0x1D0
	CVector m_vecLastAboveWaterCamPosition;	// 0x1E0
	CVector m_vecBufferedPlayerBodyOffset;	// 0x1F0
	CVector m_arrPreviousVectors[NUMBER_OF_VECTORS_FOR_AVERAGE];	// 0x200
	CVector m_aTargetHistoryPos[4];		// 0x220
	int32 m_aTargetHistoryTime[4];		// 0x260

	CCam() { Init(); }
	void Init();
	void Process();
	void ProcessSpecialHeightRoutines();
	void GetVectorsReadyForRsl();
	bool GetBoatLook_L_R_HeightOffset(float &offset);
	void LookBehind();
	void LookRight(bool bLookRight);	// 2936b8
	void ClipIfPedInFrontOfPlayer();
	void KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const float &alpha, const float &beta, const float &fov);
	bool Using3rdPersonMouseCam();
	bool GetWeaponFirstPersonOn();
	bool IsTargetInWater();
	void MakePedsCloseToCamVanish();
	CVector GetFreeAimPositionAbovePlayer(CPed *ped);
	bool RotCamIfInFrontCar(const CVector &targetCoors, float targetOrientation);
	void Process_1stPerson(const CVector &cameraTarget, float, float, float);
	void Process_BehindCar(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_Fight_Cam(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_Fixed(const CVector &cameraTarget, float, float, float);
	void Process_FlyBy(const CVector &, float, float, float);
	void GetAlphaLimits(float *maxAlpha, float *minAlpha);	// 0x297BC8, name ours
	void Process_M16_1stPerson(const CVector &cameraTarget, float, float, float);
	void Process_Player_Fallen_Water(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_SpecialFixedForSyphon(const CVector &cameraTarget, float, float, float);
	bool Process_WheelCam(const CVector &, float, float, float);
	bool unk_2999d0();			// always false
	void ClampSourceInArea();	// 0x299930, name ours
	void Process_AimWeapon(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_FollowPed_SA(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_FollowCar_SA(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_LightHouse(const CVector &cameraTarget, float, float, float);
	void Process_Circle(const CVector &cameraTarget, float, float, float);
	void ProcessPedsDeadBaby();
	bool ProcessArrestCamOne();
	bool ProcessArrestCamTwo();
	bool Process_DW_HeliChaseCam(bool bCheckOnly);	// film cameras, in Camera.cpp
	bool Process_DW_CamManCam(bool bCheckOnly);
	bool Process_DW_BirdyCam(bool bCheckOnly);
	bool Process_DW_PlaneSpotterCam(bool bCheckOnly);
	bool Process_DW_DogFightCam(bool bCheckOnly);
	bool Process_DW_FishCam(bool bCheckOnly);
	bool Process_DW_PlaneCam1(bool bCheckOnly);
	bool Process_DW_PlaneCam2(bool bCheckOnly);
	bool Process_DW_PlaneCam3(bool bCheckOnly);
	void GetCoreDataForDWCineyCamMode(CEntity *&target, CVehicle *&vehicle, CVector &targetPos, CVector &camPos, CVector &up, CVector &right, CVector &forward, CVector &moveSpeed, float &speed, CVector &turnSpeed, float &turnSpeedMag, struct CColSphere &sphere);	// 381af0; this and the next three: names as in San Andreas
	void CacheLastSettingsDWCineyCam();	// 381db8
	void FinaliseDWCineyCamMode(const CVector &source, const CVector &target, float roll, float fov, float nearClip, float shake);	// 3825a8
	bool IsTimeToExitThisDWCineyCamMode(int32 obbeMode, const CVector &source, const CVector &target, float fraction, bool bCheckSight);	// 386d10
	bool GetLookAlongGroundPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut);
	bool GetLookFromLampPostPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut);
	bool GetLookOverShoulderPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut);
	float CalculateBoundingSphereForCam();
	void ShrinkCamUntilItFits(float minNear);
	bool DoGeometryAvoidance(const CVector &targetCoors, EFrontResolve resolve);
	void FixSourceAboveWaterLevel(const CVector &targetCoors);
};

class CCamPathSplines
{
public:
	float *m_arr_PathData;
	CCamPathSplines() { m_arr_PathData = nil; }
};

struct CQueuedMode	// 2, LCS also had duration, min and max zoom
{
	int16 Mode;
};

enum { LOOKING_BEHIND, LOOKING_LEFT, LOOKING_RIGHT, LOOKING_FORWARD };
enum { FADE_0, FADE_1, FADE_2, FADE_OUT = 0, FADE_IN, FADE_NONE };
enum { NONE = 0, INTERPOLATION, JUMP_CUT };
enum { CAMCONTROL_GAME, CAMCONTROL_SCRIPT, CAMCONTROL_2, CAMCONTROL_OBBE };	// 2 is new in VCS

enum eGroundHeightType { ENTITY_BOUNDINGBOX_BOTTOM, EXACT_GROUND_HEIGHT, ENTITY_BOUNDINGBOX_TOP };	// names as in San Andreas

class CHandShaker	// 0xB0, name as in San Andreas: the film cameras shake like one held in the hand
{
public:
	CVector m_angle;			// 0x00
	CVector m_maxAngle;			// 0x10
	CVector m_randomForce;			// 0x20
	CVector m_speed;			// 0x30
	CVector m_returnFactor;			// 0x40, a movement away from the middle gets more force
	CMatrix m_matrix;			// 0x50
	float m_minReaction, m_maxReaction;	// 0xA0
	int32 m_kickChance;			// 0xA8, one kick in so many frames
	float m_kickStrength;			// 0xAC
	CHandShaker() { Init(); }	// inline: the static initialiser 0x386EA0 constructs the matrix and calls Init
	void Init();
	void Reset();
	void Process(float scale);
};

class CDWHeliChase	// 0xC0, name ours: state of CCam::Process_DW_HeliChaseCam
{
public:
	CVector m_end;				// 0x00
	CVector m_start;			// 0x10
	float m_distAhead;			// 0x20
	float m_distBehind;			// 0x24
	float m_height;				// 0x28
	float m_distSideways;			// 0x2C
	float m_zoomInFraction;			// 0x30
	float m_fovWide;			// 0x34
	float m_fovNear;			// 0x38
	float m_leadFactor;			// 0x3C, looks ahead of the target by its speed
	float m_roll;				// 0x40
	float m_nearClip;			// 0x44
	bool m_bLookAtLastSeen;			// 0x48
	int32 m_framesToLookAtLastSeen;		// 0x4C
	int32 m_maxFramesToLookAtLastSeen;	// 0x50
	CVector m_lastSeenPos;			// 0x60
	int32 m_numTries;			// 0x70
	bool m_bSmooth;				// 0x74
	int32 m_maxFramesHidden;		// 0x78
	int32 m_framesHidden;			// 0x7C, counts down
	float m_closeDist;			// 0x80
	float m_closeDistRange;			// 0x84
	float m_closeFov;			// 0x88
	float m_minDist;			// 0x8C
	float m_radius;				// 0x90
	float m_fovRange;			// 0x94
	bool m_bWasHidden;			// 0x98
	bool m_bNoZoomIn;			// 0x9C
	float m_zoomOutStartFov;		// 0xA0
	bool m_bZoomOut;			// 0xA4
	int32 m_zoomOutStartTime;		// 0xA8
	int32 m_zoomOutEndTime;			// 0xAC
	float m_zoomOutFraction;		// 0xB0
	int32 m_zoomOutDuration;		// 0xB4
	CDWHeliChase() { Init(); }
	void Init();
	void Reset();
	void Randomise();
};

class CCamera : public CPlaceable	// 0xC10
{
public:
	uint8 ActiveCam;			// 0x50
	float m_fAvoidTheGeometryProbsTimer;	// 0x54
	bool m_bCamDirectlyBehind;		// 0x58
	bool m_bPedZoomSwitchFrozen;		// 0x5C
	bool m_bCameraJustRestored;		// 0x60
	float CamFrontXNorm;			// 0x64
	float CamFrontYNorm;			// 0x68
	CCam Cams[3];				// 0x70
	float m_fCamShakeForce;			// 0x7C0
	uint32 m_uiCamShakeStart;		// 0x7C4
	float CarZoomIndicator;			// 0x7C8
	bool m_FadeTargetIsSplashScreen;	// 0x7CC
	float GenerationDistMultiplier;		// 0x7D0
	bool m_bInATunnelAndABigVehicle;	// 0x7D4
	bool m_bJustJumpedOutOf1stPersonBecauseOfTarget;	// 0x7D8
	float LODDistMultiplier;		// 0x7DC
	bool m_bObbeCinematicCarCamOn;		// 0x7E0
	bool m_bObbeCinematicPedCamOn;		// 0x7E4
	float Orientation;			// 0x7E8
	float PedZoomIndicator;			// 0x7EC
	CQueuedMode PlayerWeaponMode;		// 0x7F0
	RslCamera *m_pRslCamera;		// 0x7F4
	CEntity *pTargetEntity;			// 0x7F8
	CGarage *pToGarageWeAreIn;		// 0x7FC
	CGarage *pToGarageWeAreInForHackAvoidFirstPerson;	// 0x800
	CVector m_RealPreviousCameraPosition;	// 0x810
	bool m_bRestoreByJumpCut;		// 0x820
	float m_ScreenReductionPercentage;	// 0x824
	float SoundDistUp;			// 0x828
	CVector m_vecCutSceneOffset;		// 0x830
	int32 WhoIsInControlOfTheCamera;	// 0x840
	bool m_WideScreenOn;			// 0x844
	bool WorldViewerBeingUsed;		// 0x848
	bool m_bInitialNodeFound;		// 0x84C in VCS set with a target by a script command (0x288050): cinema camera ordered by the script
	bool m_bAboveGroundTrainNodesLoaded;	// 0x850
	bool m_bBelowGroundTrainNodesLoaded;	// 0x854
	bool m_bCamDirectlyInFront;		// 0x858
	bool m_bcutsceneFinished;		// 0x85C
	bool m_bCullZoneChecksOn;		// 0x860
	bool m_bFirstPersonBeingUsed;		// 0x864
	bool m_bIdleOn;				// 0x868
	bool m_bInitialNoNodeStaticsSet;	// 0x86C
	bool m_bIgnoreFadingStuffForMusic;	// 0x870
	bool m_bPlayerIsInGarage;		// 0x874
	bool m_bPlayerWasOnBike;		// 0x878
	bool m_bJustCameOutOfGarage;		// 0x87C
	bool m_bJustInitalised;			// 0x880
	uint8 m_bJust_Switched;			// 0x884
	bool m_bLookingAtPlayer;		// 0x888
	bool m_bLookingAtVector;		// 0x88C
	bool m_bMoveCamToAvoidGeom;		// 0x890
	bool m_bUseNearClipScript;		// 0x894
	bool m_bStartInterScript;		// 0x898
	uint8 m_bStartingSpline;		// 0x89C
	bool m_bTargetJustBeenOnTrain;		// 0x8A0
	bool m_bTargetJustCameOffTrain;		// 0x8A4
	bool m_bUseSpecialFovTrain;		// 0x8A8
	bool m_bUseTransitionBeta;		// 0x8AC
	bool m_bUseScriptZoomValuePed;		// 0x8B0
	bool m_bUseScriptZoomValueCar;		// 0x8B4
	bool m_bWaitForInterpolToFinish;	// 0x8B8
	bool m_bWantsToSwitchWidescreenOff;	// 0x8BC
	bool m_bEnable1rstPersonCamCntrlsScript;	// 0x8C0
	bool m_bAllow1rstPersonWeaponsCamera;	// 0x8C4
	bool m_bFailedCullZoneTestPreviously;	// 0x8C8
	int32 unk_8CC;				// 0x8CC, not seen in use
	uint8 m_uiTransitionState;		// 0x8D0
	uint32 m_uiTimeLastChange;		// 0x8D4
	uint32 m_uiTimeTransitionStart;		// 0x8D8
	uint32 m_uiTransitionDuration;		// 0x8DC
	uint32 m_uiTransitionDurationTargetCoors;	// 0x8E0
	int32 m_iWorkOutSpeedThisNumFrames;	// 0x8E4
	int32 m_iNumFramesSoFar;		// 0x8E8
	int32 m_iCurrentTrainCamNode;		// 0x8EC
	int32 m_iZoneCullFrameNumWereAt;	// 0x8F0
	float CarZoomValue;			// 0x8F4
	float CarZoomValueSmooth;		// 0x8F8
	float DistanceToWater;			// 0x8FC
	float m_fAlphaDuringInterPol;		// 0x900
	float m_fBetaDuringInterPol;		// 0x904
	float m_fBetaWhenInterPol;		// 0x908
	float m_fFOVWhenInterPol;		// 0x90C
	float m_fFOVSpeedAtStartInter;		// 0x910
	float m_fStartingAlphaForInterPol;	// 0x914
	float m_PedOrientForBehindOrInFront;	// 0x918
	float m_CameraAverageSpeed;		// 0x91C
	float m_CameraSpeedSoFar;		// 0x920
	float m_fCarZoomValueScript;		// 0x924
	float m_fNearClipScript;		// 0x928
	float m_fPedZoomValue;			// 0x92C
	float m_fPedZoomValueScript;		// 0x930
	float m_fPedZoomValueSmooth;		// 0x934
	float m_fPositionAlongSpline;		// 0x938
	float SoundDistUpAsRead;		// 0x93C
	float SoundDistUpAsReadOld;		// 0x940
	float m_fStartingFOVForInterPol;	// 0x944
	float m_fMouseAccelHorzntl;		// 0x948
	float m_fMouseAccelVertical;		// 0x94C
	float m_f3rdPersonCHairMultX;		// 0x950
	float m_f3rdPersonCHairMultY;		// 0x954
	CQueuedMode m_PlayerMode;		// 0x958
	CVector m_PreviousCameraPosition;	// 0x960
	CVector m_cvecAimingTargetCoors;	// 0x970
	CVector m_vecFixedModeVector;		// 0x980
	CVector m_vecFixedModeSource;		// 0x990
	CVector m_vecFixedModeUpOffSet;		// 0x9A0
	CVector m_cvecStartingSourceForInterPol;	// 0x9B0
	CVector m_cvecStartingTargetForInterPol;	// 0x9C0
	CVector m_cvecStartingUpForInterPol;	// 0x9D0
	CVector m_cvecSourceSpeedAtStartInter;	// 0x9E0
	CVector m_cvecTargetSpeedAtStartInter;	// 0x9F0
	CVector m_cvecUpSpeedAtStartInter;	// 0xA00
	CVector m_vecSourceWhenInterPol;	// 0xA10
	CVector m_vecTargetWhenInterPol;	// 0xA20
	CVector m_vecUpWhenInterPol;		// 0xA30
	CVector m_vecClearGeometryVec;		// 0xA40
	CVector m_vecGameCamPos;		// 0xA50
	CVector SourceDuringInter;		// 0xA60
	CVector TargetDuringInter;		// 0xA70
	CVector UpDuringInter;			// 0xA80
	CCamPathSplines *m_arrPathArray;	// 0xA90, MAX_NUM_OF_SPLINETYPES of them, allocated
	CMatrix m_cameraMatrix __attribute__((aligned(16)));			// 0xAA0
	uint8 m_bFading;			// 0xAF0
	uint8 m_bFadingStatusForScript;		// 0xAF1
	float m_fFLOATingFade;			// 0xAF4
	bool m_bGarageFixedCamPositionSet;	// 0xAF8
	bool m_vecDoingSpecialInterPolation;	// 0xAFC
	bool m_bScriptParametersSetForInterPol;	// 0xB00
	uint8 m_bMusicFading;			// 0xB04
	uint8 m_bRestoreVolumeAfterWideScreen;	// 0xB05, set when the script turns the wide screen off
	CMatrix m_viewMatrix __attribute__((aligned(16)));			// 0xB10
	const CMatrix &GetViewMatrix() const { return m_viewMatrix; }
	CVector m_vecFrustumNormals[4];		// 0xB60
	float m_fFLOATingFadeMusic;		// 0xBA0
	float m_fTimeToFadeOut;			// 0xBA4
	float m_fTimeToFadeMusic;		// 0xBA8
	float m_fFractionInterToStopMoving;	// 0xBAC
	float m_fFractionInterToStopCatchUp;	// 0xBB0
	float m_fFractionInterToStopMovingTarget;	// 0xBB4
	float m_fFractionInterToStopCatchUpTarget;	// 0xBB8
	float m_fScriptPercentageInterToStopMoving;	// 0xBBC
	float m_fScriptPercentageInterToCatchUp;	// 0xBC0
	uint32 m_fScriptTimeForInterPolation;	// 0xBC4
	int16 m_iFadingDirection;		// 0xBC8
	int32 m_iModeObbeCamIsInForCar;		// 0xBCC
	int16 m_iModeToGoTo;			// 0xBD0
	int16 m_iMusicFadingDirection;		// 0xBD2
	int16 m_iTypeOfSwitch;			// 0xBD4
	CMBlur m_mblur;				// 0xBD8
	void SetDrunkBlur(float f) { m_mblur.SetDrunkBlur(f); }

	static bool m_bUseMouse3rdPerson;

	CCamera() { Init(); }
	void Init();
	void Process();
	void CamControl();
	void UpdateTargetEntity();
	void UpdateSoundDistances();
	void CamShake(float strength, float x, float y, float z);
	uint8 Get_Just_Switched_Status();
	void AvoidTheGeometry(const CVector &source, const CVector &targetPos, CVector &newSource, float fov);
	bool GetArrPosForVehicleType(eVehicleAppearance apperance, int32 &index);
	void TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller);
	void TakeControlNoEntity(const CVector &position, int16 typeOfSwitch, int32 controller);
	void TakeControlWithSpline(int16 typeOfSwitch);
	void Restore();
	void ClearDrunkBlur() { m_mblur.ClearDrunkBlur(); }	// inline, name ours: CGameLogic::RestorePlayerStuffDuringResurrection
	void RestoreWithJumpCut();	// 0x37C0E8: no parameter in VCS
	void SetCamPositionForFixedMode(const CVector &source, const CVector &upOffset);
	void StartTransition(int16 mode);
	void StartTransitionWhenNotFinishedInter(const int16 &mode) { m_vecDoingSpecialInterPolation = true; StartTransition(mode); }
	void StoreValuesDuringInterPol(CVector &source, CVector &target, CVector &up, float &fov);
	void SetWideScreenOn();
	void SetWideScreenOff();
	void ProcessWideScreenOn();
	void DrawBordersForWideScreen();
	bool IsItTimeForNewcam(int32 obbeMode, int32 time);
	bool TryToStartNewCamMode(int32 obbeMode);
	void DontProcessObbeCinemaCamera();
	void ProcessObbeCinemaCameraCar();
	void ProcessObbeCinemaCameraBoat();
	void ProcessObbeCinemaCameraHeli();
	void ProcessObbeCinemaCameraPed();
	void LoadPathSplines(CCamPathSplines *splines);
	void DeleteCutSceneCamDataMemory();
	void FinishCutscene();
	float GetPositionAlongSpline();
	uint32 GetCutSceneFinishTime();
	void SetCamCutSceneOffSet(const CVector &pos);
	void SetPercentAlongCutScene(float percent);
	void SetParametersForScriptInterpolation(float stopMoving, float catchUp, uint32 time);
	void SetZoomValueFollowPedScript(int16 dist);
	void SetZoomValueCamStringScript(int16 dist);
	void SetNearClipScript(float clip);
	void ProcessFade();
	void ProcessMusicFade();
	void Fade(float timeout, int16 direction);
	void SetFadeColour(uint8 r, uint8 g, uint8 b);
	uint8 GetFading() { return m_bFading; }
	int32 GetFadingDirection() { if(!m_bFading) return FADE_NONE; return m_iFadingDirection == FADE_IN; }
	uint8 GetFadingStatusForScript();
	int32 GetScreenFadeStatus();
	void RenderMotionBlur();
	void UpdatePlayerVehicleSpeedBlur();
	int32 GetLookDirection();
	bool GetLookingForwardFirstPerson();
	bool GetLookingLRBFirstPerson();
	void SetCameraDirectlyInFrontForFollowPed_CamOnAString();
	void SetCameraDirectlyBehindForFollowPed_CamOnAString();
	void SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom);
	void ClearPlayerWeaponMode();
	void UpdateAimingCoors(const CVector &coors);
	bool Find3rdPersonCamTargetVector(float dist, CVector pos, CVector &source, CVector &target);
	float Find3rdPersonQuickAimPitch();
	bool Using1stPersonWeaponMode();
	void SetRslCamera(RslCamera *camera);
	CVector &GetGameCamPosition();
	void CalculateDerivedValues();
	void UpdateViewMatrix();
	float CalculateGroundHeight(eGroundHeightType type);	// 381818, name as in San Andreas
	float GetHeightOverGround();	// 381ab0, name ours
	bool IsSphereVisible(const CVector &center, float radius, const CMatrix *mat);	// 3816f8
	bool IsSphereVisible(const CVector &center, float radius) { return IsSphereVisible(center, radius, &m_cameraMatrix); }	// inline again in VCS
};
extern CCamera TheCamera;
void MakeAngleLessThan180(float &angle);	// 0x277E28
void CamShakeNoPos(CCamera *camera, float strength);
void WellBufferMe(float target, float *currentValue, float *currentSpeed, float maxSpeed, float acceleration, bool isAngle);
