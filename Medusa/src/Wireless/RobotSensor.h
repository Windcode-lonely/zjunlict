#ifndef _ROBOT_FILTERED_INFO_H_
#define _ROBOT_FILTERED_INFO_H_

//#include <CommControl.h>
#include <singleton.h>
#include "staticparams.h"

/*
* 小车本体感知信息接收处理 created by qxz
*/

/// 预定义的一些常量宏
#define MAX_STORE_SIZE 5  // 保留最近5帧的信息
#define NO_KICK 0
#define IS_FLAT_KICK_ON 1
#define IS_CHIP_KICK_ON 2
#define LOWEST_ENERGY 0
#define LOW_ENERGY 1
#define NORMAL_ENERGY 2
#define HIGH_ENERGY 3
#define HIGHEST_ENERGY 4
#include <mutex>
#include "parammanager.h"
#include "GDebugEngine.h"
#include "VisionModule.h"

enum infraredState{
    INFRARED_NORMAL = 0,    //正常工作
    INFRARED_OFF = 1,       //无红外
    INFRARED_ON = 2,        //红外常亮
    INFRARED_BLINK = 3      //红外闪烁
};
struct RobotMsg{
    std::mutex _mutex;
    bool infrared;
    int fraredOn;
    int fraredOff;
    int mayinfrared;
    int lastfakefraredOn;
    bool lastinfrared;
    int lastfraredOn;
    int realfraredOff; // 记录硬件的fraredOff
    infraredState infraredStatus;
    bool haveIMU;
    double battery;
    unsigned char flat_kick;
    unsigned char chip_kick;
    CGeoPoint dribblePoint;
    RobotMsg():infrared(false),fraredOn(0),fraredOff(0),mayinfrared(0),lastfakefraredOn(0),lastfraredOn(0),realfraredOff(0),lastinfrared(false),infraredStatus(INFRARED_NORMAL),haveIMU(false),battery(0.0),flat_kick(0),chip_kick(0),dribblePoint(CGeoPoint(-99990,-99990)){
    }
    void reset(){
        dribblePoint = CGeoPoint(-99990,-99990);
    }
};

struct InfraredConfidence{
    std::mutex _mutex;
    long long int judgeFrame;   //用于判断的总帧数
    long long int wrongFrame; //判断错误的帧数
    double confidence;          //置信度
    InfraredConfidence():judgeFrame(0),wrongFrame(0),confidence(0.0){
    }
};

/// 机器人本体感知信息
class CRobotSensor{
private:
    bool checkPossibleInfrared(const bool ballValid,const CGeoPoint& ballPos,const PlayerVisionT& player){
        const auto playerPos = player.RawPos();
        const auto playerDir = player.RawDir();
        const auto player2Ball = ballPos - playerPos;
        if(ballValid && Utils::IsInField(ballPos,-PARAM::Field::PITCH_MARGIN) && std::abs(Utils::Normalize(player2Ball.dir() - playerDir)) < M_PI/(USE_VISION_FRARED? 4 : 3) && player2Ball.mod() < 140){
            return true;
        }
        if(!ballValid){
            return true;
        }
        return false;
    }

    // 只有返回true才代表check结果有效，即mayhaveball可信
    bool checkLoosePossibleInfrared(const CVisionModule* pVision, MobileVisionT ball, const PlayerVisionT& player, bool& mayhaveball){
        static MobileVisionT lastBall;
        static int lastCycle = 0;
        mayhaveball = true;
        if(ball.Valid() && !Utils::IsInField(ball.RawPos(),-PARAM::Field::PITCH_MARGIN)) return false;  //球坐标不合法，无法判断
        if(!ball.Valid()){
            // if(pVision->getCycle() - lastCycle < PARAM::Vision::FRAME_RATE/2 && lastCycle != 0){
            //     ball = lastBall;
            // }
            // else return false; //球invalid，且lastball无效，故无法判断
            return false;
        }
        else{
            lastBall = ball;
            lastCycle = pVision->getCycle();
        }
        CVector player2Ball = ball.RawPos() - player.RawPos();
        CVector playerDir = Utils::Polar2Vector(1 ,player.RawDir());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,1000),QString("dist: %1").arg(player2Ball.mod()).toLatin1(), COLOR_YELLOW);
        if(player2Ball.mod() < PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER * 5){   //为了确保所有持球都被判为mayhaveball，故不使用角度，以防ball invalid导致的误判
            mayhaveball = true;
        }
        else mayhaveball = false;
        return true;
    }

    // 只有返回true才代表check结果有效，即mayhaveball可信
    bool checkStrictPossibleInfrared(const CVisionModule* pVision, MobileVisionT ball, const PlayerVisionT& player, bool& mayhaveball){
        static MobileVisionT lastBall;
        static int lastCycle = 0;
        mayhaveball = false;
        if(ball.Valid() && !Utils::IsInField(ball.RawPos(),-PARAM::Field::PITCH_MARGIN)) return false;  //球坐标不合法，无法判断
        if(!ball.Valid()){
            // if(pVision->getCycle() - lastCycle < PARAM::Vision::FRAME_RATE/2 && lastCycle != 0){
            //     ball = lastBall;
            // }
            // else 
            return false; //球invalid，且lastball无效，故无法判断
        }
        else{
            lastBall = ball;
            lastCycle = pVision->getCycle();
        }

        CVector player2Ball = ball.RawPos() - player.RawPos();
        CVector playerDir = Utils::Polar2Vector(1 ,player.RawDir());
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,800),QString("dist: %1 angle: %2").arg(player2Ball.mod()).arg(abs(player2Ball.theta(playerDir))/M_PI*180).toLatin1(), COLOR_YELLOW);
        if(player2Ball.mod() < 140 && abs(player2Ball.theta(playerDir))< M_PI / 6) {   //假红外判断条件
            mayhaveball = true;
        }
        else mayhaveball = false;
        return true;
    }
    bool isSim = false;
public:
	// 构造函数
    CRobotSensor() {
        ZSS::ZParamManager::instance()->loadParam(DEBUG_DEVICE,"Debug/DeviceMsg",false);
        ZSS::ZParamManager::instance()->loadParam(USE_VISION_FRARED,"Alert/UseVisionFrared",false);
        ZSS::ZParamManager::instance()->loadParam(IS_YELLOW, "ZAlert/IsYellow", false);
        ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    }
	// 析构函数
	~CRobotSensor() {}

    // 机器人红外是否处于低置信度状态
    bool isInfConfLow(int num){
        bool ret = false;
        infConf[num]._mutex.lock();
        if(infConf[num].confidence < 0.9 && infConf[num].judgeFrame > 100){ //置信度小于0.9且判断帧数大于100
            ret = true;
        }
        else{
            ret = false;
        }
        infConf[num]._mutex.unlock();
        return ret;
    }

    double getInfQua(int num){
        double ret;
        infConf[num]._mutex.lock();
        ret = infConf[num].judgeFrame > 100 ? infConf[num].confidence : 1;
        infConf[num]._mutex.unlock();
        return ret;
    }

    // 全局更新接口
    void Update(const CVisionModule* pVision){
        bool VERBOSE = true;
        static const int MAX_FRARED = 999;
        // static const int BLINK_THRESHOLD = PARAM::Vision::FRAME_RATE/7;      //红外闪烁的阈值
        // static const int INF_STABLE_THRESHOLD = PARAM::Vision::FRAME_RATE/2; //红外状态稳定的阈值
        static const double DEBUG_X = 0;//-PARAM::Field::PITCH_LENGTH / 12;
        static const double DEBUG_TEXT_LENGTH = 200.0;
        static const double DEBUG_X_STEP = PARAM::Field::PITCH_LENGTH / 30;
        static const double DEBUG_Y = -PARAM::Field::PITCH_WIDTH * 5 / 10 + PARAM::Field::PITCH_WIDTH / 5;
        static const double DEBUG_Y_STEP = -PARAM::Field::PITCH_WIDTH / 45;
        const bool ballValid = pVision->ball().Valid();
        const auto ballPos = pVision->ball().Pos();
        for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
            robotMsg[i]._mutex.lock();
            if(robotMsg[i].chip_kick > 0)
                robotMsg[i].chip_kick--;
            if(robotMsg[i].flat_kick > 0)
                robotMsg[i].flat_kick--;
            if(!Utils::IsInField(robotMsg[i].dribblePoint,-PARAM::Field::PITCH_MARGIN)) robotMsg[i].dribblePoint = (pVision->ourPlayer(i).RawPos()+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER,pVision->ourPlayer(i).RawDir()));
            if(robotMsg[i].infrared && checkPossibleInfrared(ballValid,ballPos,pVision->ourPlayer(i))){
                robotMsg[i].fraredOn = robotMsg[i].fraredOn >= MAX_FRARED ? MAX_FRARED : robotMsg[i].fraredOn + 1;
                robotMsg[i].fraredOff = 0;
                robotMsg[i].realfraredOff = 0;
            }else{
                robotMsg[i].infrared = false;
                // if(robotMsg[i].fraredOff == 0) robotMsg[i].lastfraredOn = robotMsg[i].fraredOn;
                if(robotMsg[i].fraredOff > (USE_VISION_FRARED ? -1 : 3)) {
                    robotMsg[i].dribblePoint = (pVision->ourPlayer(i).RawPos()+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER,pVision->ourPlayer(i).RawDir()));
                    robotMsg[i].fraredOn = 0;
                }
                robotMsg[i].fraredOff = robotMsg[i].fraredOff >= MAX_FRARED ? MAX_FRARED : robotMsg[i].fraredOff + 1;
                robotMsg[i].realfraredOff = robotMsg[i].realfraredOff >= MAX_FRARED ? MAX_FRARED : robotMsg[i].realfraredOff + 1;
            }
            if(robotMsg[i].fraredOn){
                GDebugEngine::Instance()->gui_debug_arc(robotMsg[i].dribblePoint,1000,0,360,COLOR_BLACK);
                GDebugEngine::Instance()->gui_debug_msg(robotMsg[i].dribblePoint,QString::number(i).toLatin1(),COLOR_BLACK);
            }
            // robotMsg[i].infrared = false;
            // robotMsg[i].lastinfrared = robotMsg[i].infrared;
            robotMsg[i]._mutex.unlock();
        }

        /* 大致逻辑：
         * 在硬件红外的基础上，用视觉信息来判断红外是否正常工作，给出置信度，并对红外状态进行修正(只修正红外常亮)
            * 1. 硬件红外亮，只需简单判断（checkLoose）是否合理，检测是否“红外常亮”
            * 2. 硬件红外灭，需要检测是否存在“红外常灭”、“红外闪烁”
                * 2.1. checkLoose判断是否有可能有红外
                * 2.2. 如果可能有红外，judgeFrame++；checkStrict判断是否应该有红外，如果应该有红外，则wrongFrame++
                * 2.3. 根据judgeFrame和wrongFrame计算置信度。为了保证一定的实时性，在judgeFrame达到1000后清零。
         */
        if(USE_VISION_FRARED){
            int debugX = -2500;
            int debugY = 1000;
            int debugStep = 80;
            for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
                if(pVision->ourPlayer(i).Valid()){
                    std::lock(robotMsg[i]._mutex, infConf[i]._mutex);
                    
                    if(robotMsg[i].infrared){
                        infConf[i].judgeFrame++;
                        bool mayhaveball;
                        if(checkLoosePossibleInfrared(pVision,pVision->ball(),pVision->ourPlayer(i),mayhaveball)){
                            if (!mayhaveball) {
                                robotMsg[i].infrared = false;
                                robotMsg[i].fraredOn = 0;
                                robotMsg[i].fraredOff = robotMsg[i].fraredOff >= MAX_FRARED ? MAX_FRARED : robotMsg[i].fraredOff + 1;
                                // robotMsg[i].infraredStatus = INFRARED_ON;
                                infConf[i].wrongFrame++;
                                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(debugX, debugStep * i+debugY ),QString("on and wrong").toLatin1(), COLOR_YELLOW); //on/off为硬件红外，后者为判断
                            }
                            // else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(debugX, debugStep * i+debugY ),QString("on and normal").toLatin1(), COLOR_YELLOW);
                        }
                        // else GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(debugX, debugStep * i+debugY ),QString("on and cannot judge").toLatin1(), COLOR_YELLOW); //视觉信息无法判断红外
                        robotMsg[i].mayinfrared = 0;
                        robotMsg[i].lastfakefraredOn = robotMsg[i].fraredOn;
                    }
                    else{
                            bool mayhaveball;
                            if(checkLoosePossibleInfrared(pVision,pVision->ball(),pVision->ourPlayer(i),mayhaveball)){
                                if (mayhaveball) {
                                    infConf[i].judgeFrame++;    //可能有红外，judgeFrame增加
                                    if(checkStrictPossibleInfrared(pVision,pVision->ball(),pVision->ourPlayer(i),mayhaveball)){
                                        if(mayhaveball&&robotMsg[i].lastinfrared&&robotMsg[i].realfraredOff < 3){
                                                // robotMsg[i].infrared = true;
                                                // robotMsg[i].fraredOn = robotMsg[i].lastfraredOn+1;
                                                robotMsg[i].lastfakefraredOn = robotMsg[i].lastfraredOn++;
                                                // robotMsg[i].fraredOff = 0;
                                                infConf[i].wrongFrame++;
                                            if(VERBOSE)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(debugX, debugStep * i+debugY ),QString("off and wrong").toLatin1(), COLOR_YELLOW);
                                        }
                                        else{ 
                                            // if(VERBOSE)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(debugX, debugStep * i+debugY ),QString("off and loose have but strict not").toLatin1(), COLOR_YELLOW); //不符合红外严格判断的条件 
                                            robotMsg[i].mayinfrared = 0;
                                            robotMsg[i].lastfakefraredOn = robotMsg[i].fraredOn;
                                        }
                                    }
                                    else{ 
                                        robotMsg[i].infrared = robotMsg[i].lastinfrared;
                                        if(robotMsg[i].infrared){
                                            robotMsg[i].fraredOn = robotMsg[i].mayinfrared>3 ? robotMsg[i].lastfakefraredOn+1 : robotMsg[i].fraredOn+1;
                                            if(robotMsg[i].fraredOn >= MAX_FRARED) robotMsg[i].fraredOn = MAX_FRARED;
                                            robotMsg[i].fraredOff = 0;
                                            infConf[i].wrongFrame++;
                                            if(robotMsg[i].mayinfrared > 0){
                                                robotMsg[i].lastfakefraredOn = robotMsg[i].fraredOn;
                                                robotMsg[i].mayinfrared++;
                                            }
                                        }
                                        else{
                                            robotMsg[i].fraredOff = robotMsg[i].fraredOff+1;
                                            if(robotMsg[i].fraredOff >= MAX_FRARED) robotMsg[i].fraredOff = MAX_FRARED;
                                            robotMsg[i].fraredOn = 0;
                                        }
                                        
                                        // if(VERBOSE)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(debugX, debugStep * i+debugY ),QString("off and cannot judge, last:%1").arg(robotMsg[i].lastinfrared?"on":"off").toLatin1(), COLOR_YELLOW);
                                    }
                                }
                                else{ 
                                    // if(VERBOSE)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(debugX, debugStep * i+debugY ),QString("off and normal").toLatin1(), COLOR_YELLOW);
                                    robotMsg[i].mayinfrared = 0;
                                    robotMsg[i].lastfakefraredOn = robotMsg[i].fraredOn;
                                }
                            }
                            else{
                                // if(robotMsg[i].infrared != robotMsg[i].lastinfrared) infConf[i].wrongFrame++;
                                // robotMsg[i].infrared = robotMsg[i].lastinfrared;
                                robotMsg[i].mayinfrared = 0;
                                robotMsg[i].lastfakefraredOn = robotMsg[i].fraredOn;
                                // if(VERBOSE)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(debugX, debugStep * i+debugY ),QString("off and cannot judge").toLatin1(), COLOR_YELLOW);
                            }
                    }
                    robotMsg[i].lastinfrared = robotMsg[i].infrared;
                    robotMsg[i].lastfraredOn = robotMsg[i].fraredOn;

                    if(infConf[i].judgeFrame!=0)infConf[i].confidence = 1 - (double)(infConf[i].wrongFrame) / (double)infConf[i].judgeFrame;
                    else infConf[i].confidence = 1;
                    if(infConf[i].judgeFrame>1000){
                        infConf[i].judgeFrame = 0;
                        infConf[i].wrongFrame = 0;
                    }
                    robotMsg[i]._mutex.unlock();
                    infConf[i]._mutex.unlock();
                }
                else{
                    infConf[i]._mutex.lock();
                    infConf[i].confidence = 1;
                    infConf[i]._mutex.unlock();
                }
            }
        }

        if(DEBUG_DEVICE){
            QString ID = "ID  : ";
            QString infrared = "INF : ";
            QString flagkick = "FLA : ";
            QString chipkick = "CHI : ";
            QString fraredon = "FON : ";
            QString fraredof = "FOF : ";
            QString infraredConf = "CON : ";
            QString infJudge = "JUG : ";
            QString infWrong = "WRO : ";
            QTextStream id_stream(&ID);
            QTextStream infrared_stream(&infrared);
            QTextStream flagkick_stream(&flagkick);
            QTextStream chipkick_stream(&chipkick);
            QTextStream fraredon_stream(&fraredon);
            QTextStream fraredof_stream(&fraredof);
            QTextStream infraredConf_stream(&infraredConf);
            QTextStream infJudge_stream(&infJudge);
            QTextStream infWrong_stream(&infWrong);

            for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
                // robotMsg[i]._mutex.lock();
                std::lock(robotMsg[i]._mutex, infConf[i]._mutex);
                id_stream << qSetFieldWidth(5) << i;
                infrared_stream << qSetFieldWidth(5) << (robotMsg[i].infrared  ? "1" : "0");
                flagkick_stream << qSetFieldWidth(5) << (robotMsg[i].flat_kick ? "1" : "0");
                chipkick_stream << qSetFieldWidth(5) << (robotMsg[i].chip_kick ? "1" : "0");
                fraredon_stream << qSetFieldWidth(5) << (robotMsg[i].fraredOn);
                fraredof_stream << qSetFieldWidth(5) << (robotMsg[i].fraredOff);
                infraredConf_stream << qSetFieldWidth(5);
                infJudge_stream << qSetFieldWidth(5) << (infConf[i].judgeFrame);
                infWrong_stream << qSetFieldWidth(5) << (infConf[i].wrongFrame);
                robotMsg[i]._mutex.unlock();
                infConf[i]._mutex.unlock();
                if(USE_VISION_FRARED){
                    int color = 3; //默认颜色
                    if(isInfConfLow(i)){
                        color = 1; //低置信度,red
                    }
                    int sgn = 1;
                    sgn = IS_YELLOW ? -1 : 1;
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-100+DEBUG_X+sgn*160*(i+2),DEBUG_Y+DEBUG_Y_STEP * 5),QString("%1").arg(infConf[i].confidence,0,'f',2).toLatin1(),color,0,40);
                }
            }
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * -1),ID.toLatin1(),COLOR_YELLOW,0,40);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * 0),infrared.toLatin1(),COLOR_YELLOW,0,40);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * 1),flagkick.toLatin1(),COLOR_YELLOW,0,40);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * 2),chipkick.toLatin1(),COLOR_YELLOW,0,40);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * 3),fraredon.toLatin1(),COLOR_YELLOW,0,40);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * 4),fraredof.toLatin1(),COLOR_YELLOW,0,40);
            if(USE_VISION_FRARED){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * 5),infraredConf.toLatin1(), COLOR_YELLOW,0,40);
                // if(VERBOSE){
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * 6),infJudge.toLatin1(), COLOR_YELLOW,0,40);
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(DEBUG_X,DEBUG_Y+DEBUG_Y_STEP * 7),infWrong.toLatin1(), COLOR_YELLOW,0,40);
                // }
            }
        }

        for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
            int debugy = 100;
            if(pVision->ourPlayer(i).Valid()){
                if(!IsIMUAvailable(i)&&pVision->ourPlayer(i).Valid()){
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,400+i*debugy),QString("ID:%1 IMU not available!!!!!!!!!!!!!!!!!!!!").arg(i).toLatin1(),COLOR_GREEN);
                }
            }
        }

        std::vector<int> imu_unavailable;
        std::vector<int> low_battery;
        std::vector<int> normal;

        for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if(!pVision->ourPlayer(i).Valid())continue;
            if (!IsIMUAvailable(i)) {
                imu_unavailable.push_back(i);
            } else if(getBattery(i) < 0.5) {
                low_battery.push_back(i);
            }else{
                normal.push_back(i);
            }
        }

        auto cmp = [this](int a, int b) {
            return getInfQua(a) < getInfQua(b);
        };
        std::sort(imu_unavailable.begin(), imu_unavailable.end(), cmp);
        std::sort(low_battery.begin(), low_battery.end(), cmp);
        std::sort(normal.begin(), normal.end(), cmp);

        int index = 0;
        for (int id : imu_unavailable) {
            problemQueue.push_back(id);
            index++;
            if(VERBOSE)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3600 + index * 200, -3600),
                QString("%1").arg(id).toLatin1(), COLOR_RED);
        }
        for (int id : low_battery) {
            problemQueue.push_back(id);
            index++;
            if(VERBOSE)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3600 + index * 200, -3600),
                QString("%1").arg(id).toLatin1(), COLOR_YELLOW);
        }
        for(int id : normal){
            normalQueue.push_back(id);
            index++;
            if(VERBOSE)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3600 + index * 200, -3600),
                QString("%1").arg(id).toLatin1(), COLOR_GREEN);
        }


        // for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
        //     int num = getQualityRobot(i);
        //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3600+i*200),QString("%1").arg(num).toLatin1());
        // }
    }

    void reset(int num){
        robotMsg[num].reset();
    }
	// 小车是否产生红外信号，一般表示球在嘴前方
    bool IsInfraredOn(int num)              {if (num == -1) return false; else return robotMsg[num].infrared; }

    int fraredOn(int num) { return robotMsg[num].fraredOn; }

    int fraredOff(int num) { return robotMsg[num].fraredOff; }

    int IsIMUAvailable(int num) {
        if(isSim) return true;
        bool ret;
        // std::cout << "Thread " << pthread_self() << " attempting lock" << std::endl;
        robotMsg[num]._mutex.lock();
        ret = robotMsg[num].haveIMU;
        robotMsg[num]._mutex.unlock();
        // std::cout << "Thread " << pthread_self() << " releasing lock" << std::endl;
        return ret;
    }

    double getBattery(int num) {
        double ret;
        robotMsg[num]._mutex.lock();
        ret = robotMsg[num].battery;
        robotMsg[num]._mutex.unlock();
        return ret;
    }

    // //返回质量排名为index的车号（由差到好）
    // int getQualityRobot(int index){ return robotQuality[index];}

    CGeoPoint dribblePoint(int num) { return robotMsg[num].dribblePoint; }

	// 小车有否启动平射或挑射的机构
    int IsKickerOn(int num) {
        if(robotMsg[num].chip_kick > 0)
            return IS_CHIP_KICK_ON;
        else if(robotMsg[num].flat_kick > 0)
            return IS_FLAT_KICK_ON;
        else
            return 0;
    }
	
	// 小车是否控制着球，要修改
    bool isBallControled(int num)			{ return robotMsg[num].infrared; }

    RobotMsg robotMsg[PARAM::Field::MAX_PLAYER];
    std::vector<int> problemQueue;//前者imu有问题，后者电量低于20%
    std::vector<int> normalQueue;//红外从差到好
    InfraredConfidence infConf[PARAM::Field::MAX_PLAYER];   //红外置信度
    bool DEBUG_DEVICE;
    bool USE_VISION_FRARED;
    bool IS_YELLOW;
};

typedef NormalSingleton< CRobotSensor > RobotSensor;			// 全局访问接口
#endif
