#ifndef _GLOBAL_H_
#define _GLOBAL_H_

#include "VisionModule.h"
#include "DribbleStatus.h"
#include "KickStatus.h"
#include "GDebugEngine.h"
#include "WorldModel.h"
#include "singleton.h"
#include "KickDirection.h"
#include "guardpos.h"
#include "GuardPosV2.h"
#include "GuardPosV3.h"
#include "ChipBallJudge.h"
#include "BestPlayer.h"
#include "defence/DefenceInfo.h"
#include "SupportPos.h"
#include "AssistPoint.h"
#include "GetLuaData.h"
#include "SkillUtils.h"
#include "messidecision.h"
#include "messidecisionnew.h"
#include "passChanllenge.h"
#include "defencesquence.h"
#include "ZJUmotion.h"
//#include "XBoxControl.h"
#include "GamepadMonitor.h"
extern CVisionModule*  vision;
extern CKickStatus*    kickStatus;
extern CDribbleStatus* dribbleStatus;
extern CGDebugEngine*  debugEngine;
extern CWorldModel*	   world;
extern CKickDirection* kickDirection;
extern CGuardPos* guardpos;
extern CGuardPosV2* guardposV2;
extern CGuardPosV3* guardposV3;
extern SkillUtils* skillUtils;
//extern CBestPlayer* bestPlayer;
extern CDefenceInfo* defenceInfo;
extern CMessiDecision* messi;
extern CMessiDecisionNew* messinew;
extern CBallModel* ballmodel;
// extern CPassRectangle* passrec;
//extern CGetLuaData* getluadata;
extern CDefenceSquence* defenceSquence;
extern CZJUmotion* zjumotion;
//extern XBoxControl* xboxControl;
extern CGamepadMonitor* gamepadMonitor;
void initializeSingleton();
#endif
