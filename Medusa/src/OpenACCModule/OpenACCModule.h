/**************************************
* OpenACC acceleration module
* Author: Chen Yeke
* Created Date: 2022/9/8
**************************************/

#ifndef __OPENACC_MODULE_H__
#define __OPENACC_MODULE_H__

#include "singleton.hpp"
#include <MultiThread.h>
#include "geometry.h"
#include "Global.h"
#include "utils.h"
#include "GDebugEngine.h"


class ACCModule{
    public:

        ACCModule();
        ~ACCModule();
        void init(const CVisionModule* pVision);
        void drawPath();
        void setLeader(int _leader);
        void setLeaderPos(CGeoPoint _leaderPos);
        void uselessFun();
        void run();
        bool isSecure(CGeoPoint target, CGeoPoint ballPos, int player, bool is_flat);
        //interaction function
        void initACC();
        void updateInfo();
        float getBestFlatPass2Q();
        int getBestReceiver2();
        CGeoPoint getBestReceiverPos2();
        CGeoPoint getBestOtherPos2();
    private:
        const CVisionModule* pVision;
        int leader;
        CGeoPoint leaderPos;
};

typedef Singleton<ACCModule> ZACCModule;
#endif //__OPENACC_MODULE_H__
