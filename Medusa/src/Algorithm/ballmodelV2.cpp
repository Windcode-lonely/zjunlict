#include "ballmodelV2.h"
#include "CMmotion.h"
#include "staticparams.h"
#include "GDebugEngine.h"
#include <iostream>
#include <QDateTime>
using namespace std;
namespace {
///flat param
// why not let friction = acc
int cnt = 0; //加速度判断持续帧数
int firstCycle = 0;
CGeoPoint firstPos;
CVector firstVel;
double  startTime;
double  nowTime;
double  lastTime;
CVector maxVel;

// 就是加速度， 不 是2倍的加速度！
double ROLL_FRICTION;
double SLIDE_FRICTION;
double VERBOSE;

//for debug
bool DYNAMIC_DEBUG = true;
bool lastRoll = false;
double sliding_dtime;
double rolling_dtime;
CGeoPoint debugPos;
double ballArriveTime;
double ballArriveDist[1000];
CGeoPoint ballp;
CVector ballv;
int i;

const double MARGIN = 10;   //判定球是否在机器人周围
}

CBallModelV2::CBallModelV2() {
    bool isSimulation;
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    if(isSimulation){
        ZSS::ZParamManager::instance()->loadParam(ROLL_FRICTION, "AlertParam/Rolling_Friction4Sim", 650.0);
        ZSS::ZParamManager::instance()->loadParam(SLIDE_FRICTION, "AlertParam/Sliding_Friction4Sim", 6000.0);
        // ROLL_FRICTION = 650;//800;//1055.0;
        // SLIDE_FRICTION = 6000;//6050.0;
    }
    else{
        ZSS::ZParamManager::instance()->loadParam(ROLL_FRICTION, "AlertParam/Rolling_Friction4Real", 260.0);
        ZSS::ZParamManager::instance()->loadParam(SLIDE_FRICTION, "AlertParam/Sliding_Friction4Real", 4000.0);
        // ROLL_FRICTION=260;
        // SLIDE_FRICTION=4000;
    }
    ZSS::ZParamManager::instance()->loadParam(VERBOSE,"Debug/ballmodelV2",false);
    isRolling = false;
    usKicked = false;
    initPos = CGeoPoint(0, 0);
    initVel = CVector(0, 0);
    maxVel = CVector(0, 0);
    criticalPos = CGeoPoint(0, 0);
    criticalVel = CVector(0, 0);
    initW = DefaultW;
    _initFlag = true;
    nowTime = -1;
    lastTime = -1;
}

void CBallModelV2::run(const CVisionModule* pVision) {
    QDateTime UTC(QDateTime::currentDateTimeUtc());
    nowTime = UTC.toMSecsSinceEpoch();
    bool ballControlled = isBallControlled(pVision);
    bool outofField = !Utils::IsInField(pVision->ball().Pos(), 0);
    static CVector lastBallVel = pVision->ball().Vel();
    CVector ballAcc;
    if(lastTime == -1){
        ballAcc = (pVision->ball().Vel() - lastBallVel)*PARAM::Vision::FRAME_RATE;
    }else{
        ballAcc = (pVision->ball().Vel() - lastBallVel)/(nowTime - lastTime)*1000;
    }
    lastBallVel = pVision->ball().Vel();
    lastTime = nowTime;
    if((!pVision->ball().Valid()) || (ballControlled || outofField || pVision->ball().Vel().mod() < 100)){
        initStatus();
    }else{
        if(_initFlag){
            initPos = pVision->ball().Pos();
            initVel = pVision->ball().Vel();
            if(initVel.mod() > maxVel.mod()){
                maxVel = initVel;
            }else{
                criticalVel = (5*initVel.mod() - 2*initW*PARAM::Field::BALL_SIZE/1000)/7 * initVel.unit();
                double dist = (pow(initVel.mod(),2) - pow(criticalVel.mod(),2)) /2 / SLIDE_FRICTION;
                criticalPos = initPos + initVel.unit() * dist;
                _initFlag = false;
                if(VERBOSE){
                    startTime = UTC.toMSecsSinceEpoch();
                    debugPos = getFinalPos(pVision) + pVision->ball().Vel().unit()*(-2.2)/3*(getFinalPos(pVision).dist(pVision->ball().Pos()));
                    ballArrivingTime(pVision,debugPos,sliding_dtime);
                    sliding_dtime += (UTC.toMSecsSinceEpoch() - startTime)/1000;
                    ballp = pVision->ball().Pos();
                    ballv = pVision->ball().Vel();
                    i=0;
                    for (ballArriveTime = 0; ballArriveTime < 1; ballArriveTime += 0.4 *15* 0.01429) {
                        ballArriveDist[i] = flatMoveDist(pVision->ball().Vel(), ballArriveTime);
                        i++;
                    }
                }
            }
        }else if((!isRolling) && (pVision->ball().Vel().mod() < initVel.mod()*6/7)){
            //球的加速度更靠近哪个值？
            if(ballAcc.mod() < (SLIDE_FRICTION+ROLL_FRICTION)/2){
                if(cnt == 0){
                    firstCycle = pVision->getCycle();
                    firstPos = pVision->ball().Pos();
                    firstVel = pVision->ball().Vel();
                }
                cnt++;
                if(cnt > 5){    //为了稳定，取5帧加速度满足要求
                    isRolling = true;
                    if(pVision->getCycle() - firstCycle < 10){  //用第一帧的数据
                        criticalVel = firstVel;
                        criticalPos = firstPos;
                    }
                    else{
                        criticalVel = pVision->ball().Vel();
                        criticalPos = pVision->ball().Pos();
                    }
                    initW = (5*initVel.mod() - 7*criticalVel.mod())/2/PARAM::Field::BALL_SIZE*1000;
                }
            }else{
                cnt = 0;
            }
        }
    }
    if(VERBOSE){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,100),QString("initVel:%1,initW:%2,criticalVel:%3").arg(initVel.mod()).arg(initW).arg(criticalVel.mod()).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,0),QString("isRolling:%1,_initFlag:%2,cnt:%3,lastRoll:%4").arg(isRolling).arg(_initFlag).arg(cnt).arg(lastRoll).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-100),QString("ballAcc:%1").arg(ballAcc.mod()).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_arc(initPos,50,0,360,COLOR_PURPLE);
        QDateTime UTC(QDateTime::currentDateTimeUtc());
        double ctime,ftime;
        // bool canArrive;
        // debugPos = criticalPos + pVision->ball().Vel().unit()*500;
        if(DYNAMIC_DEBUG|| !lastRoll && isRolling){
            /*canArrive = */ballArrivingTime(pVision,debugPos,rolling_dtime);
            rolling_dtime += (UTC.toMSecsSinceEpoch() - startTime)/1000;
        }else if(isRolling&&lastRoll){}
        else{
            // canArrive = false;
            rolling_dtime = 0;
        }
        GDebugEngine::Instance()->gui_debug_arc(debugPos,50,0,360,COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(debugPos+CVector(0,100),QString("rolling_Time:%2").arg(rolling_dtime,3).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(debugPos+CVector(0,250),QString("sliding_Time:%2").arg(sliding_dtime,3).toLatin1(), COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_msg(criticalPos+CVector(0,100),QString("canArrive:%1 preTime:%2").arg(ballArrivingTime(pVision,criticalPos,ctime)).arg(ctime,3).toLatin1(), COLOR_RED);
        GDebugEngine::Instance()->gui_debug_arc(criticalPos,50,0,360,COLOR_RED);
        CGeoPoint finalPos = getFinalPos(pVision);
        GDebugEngine::Instance()->gui_debug_arc(finalPos,50,0,360,COLOR_PURPLE);
        // GDebugEngine::Instance()->gui_debug_msg(finalPos+CVector(0,100),QString("canArrive:%1 preTime:%2").arg(ballArrivingTime(pVision,finalPos,ftime)).arg(ftime,3).toLatin1(), COLOR_PURPLE);
        GDebugEngine::Instance()->gui_debug_line(initPos,finalPos,COLOR_PURPLE);        
        GDebugEngine::Instance()->gui_debug_msg(pVision->ball().Pos()+CVector(0,100),QString("usedTime:%1").arg((UTC.toMSecsSinceEpoch() - startTime)/1000).toLatin1(), COLOR_GREEN);
        lastRoll = isRolling;
        i = 0;
        for (ballArriveTime = 0; ballArriveTime < 1; ballArriveTime += 0.4 *15* 0.01429) {
            // GDebugEngine::Instance()->gui_debug_arc(ballp + ballv.unit() * ballArriveDist[i], 50, 0, 360, COLOR_BLUE);
            // GDebugEngine::Instance()->gui_debug_msg(ballp + ballv.unit() * ballArriveDist[i] + CVector(0, 100), QString("Time:%1").arg(ballArriveTime, 3).toLatin1(), COLOR_BLUE);
            i++;
        }
    }
}

void CBallModelV2::initStatus() {
    isRolling = false;
    initPos = CGeoPoint(0, 0);
    initVel = CVector(0, 0);
    maxVel = CVector(0, 0);
    criticalPos = CGeoPoint(0, 0);
    criticalVel = CVector(0, 0);
    initW = DefaultW;
    _initFlag = true;
    cnt = 0;
}

bool CBallModelV2::isBallControlled(const CVisionModule* pVision) {
    if(pVision->ball().Valid()) {
        //看球是否在机器人周围
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            if(pVision->ourPlayer(i).Valid()) {
                if((pVision->ourPlayer(i).Pos() - pVision->ball().Pos()).mod() < PARAM::Field::BALL_SIZE + PARAM::Vehicle::V2::PLAYER_SIZE + MARGIN) {
                    usKicked = true;
                    if(VERBOSE) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,200),QString("AroundUs!!! Num:%1").arg(i).toLatin1(), COLOR_GREEN);
                    return true;
                }
            }
            if(pVision->theirPlayer(i).Valid()) {
                if((pVision->theirPlayer(i).Pos() - pVision->ball().Pos()).mod() < PARAM::Field::BALL_SIZE + PARAM::Vehicle::V2::PLAYER_SIZE + MARGIN) {
                    usKicked = false;
                    if(VERBOSE) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,200),QString("AroundThem!!! Num:%1").arg(i).toLatin1(), COLOR_GREEN);
                    return true;
                }
            }
        }
        // 如果在我方机器人周围，usKicked=true；否则 usKicked=false
    }
    return false;
}

CGeoPoint CBallModelV2::getFinalPos(const CVisionModule* pVision){
    CVector dir = pVision->ball().Vel().unit();
    double dist;
    CGeoPoint final;
    if(isRolling){
        // dist = pow(criticalVel.mod(),2) /2 / ROLL_FRICTION;
        // final = criticalPos + dir * dist;
        dist = pow(pVision->ball().Vel().mod(),2) /2 / ROLL_FRICTION;
        final = pVision->ball().Pos() + dir * dist;
    }else{
        double cvel = (5*initVel.mod() - 2*initW*PARAM::Field::BALL_SIZE/1000)/7;
        // dist = pow(cvel,2) /2 / ROLL_FRICTION + (pow(initVel.mod(),2) - pow(cvel,2)) /2 / SLIDE_FRICTION;
        // final = initPos + dir * dist;
        dist = pow(cvel,2) /2 / ROLL_FRICTION + (pow(pVision->ball().Vel().mod(),2) - pow(cvel,2)) /2 / SLIDE_FRICTION;
        final = pVision->ball().Pos() + dir * dist;
    }
    return final;
}

// 注意返回值，false时代表时间无效
bool CBallModelV2::ballArrivingTime(const CVisionModule* pVision, const CGeoPoint& pos, double &time) {
    time = -99;
   
    double myVel = pVision->ball().Vel().mod();
    CVector dir = pVision->ball().Vel().unit();
    double targetDist = (pos - pVision->ball().Pos())*dir;
    CVector posdir = (pos - pVision->ball().Pos()).unit();
    double deldir = abs(dir.theta(posdir));
    if (deldir > PARAM::Math::PI / 12 && targetDist > 600){
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-900),QString("angDiff too large").toLatin1(),0,0,200);
        return false;
    }
    if (targetDist <= 600) targetDist = (pos- pVision->ball().Pos())*dir;
    if(isRolling){
        double finalVel2 = myVel*myVel - 2*ROLL_FRICTION*targetDist;
        if(finalVel2 < -10){    //防止精度问题
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-900),QString("cannot roll to pos").toLatin1(),0,0,200);
            return false;
        }
        else{
            if(finalVel2 < 0) finalVel2 = 0;
            time = (myVel - sqrt(finalVel2))/ROLL_FRICTION;
            return true;
        }
    }else{
        double cvel = (5*initVel.mod() - 2*initW*PARAM::Field::BALL_SIZE/1000)/7;
        double rollDist = pow(cvel,2) /2 / ROLL_FRICTION;
        double slideDist = (pow(myVel,2) - pow(cvel,2)) /2 / SLIDE_FRICTION;
        if(targetDist < slideDist){
            double v2 = myVel*myVel - 2*SLIDE_FRICTION*targetDist;
            if(v2 < 0)v2 = 0;
            time = (myVel - sqrt(v2))/SLIDE_FRICTION;
            return true;
        }else if(targetDist < slideDist + rollDist + 10){   //防止精度问题
            double v2 = cvel*cvel - 2*ROLL_FRICTION*(targetDist-slideDist);
            if(v2 < 0)v2 = 0;
            time = (myVel - cvel)/SLIDE_FRICTION + (cvel - sqrt(v2))/ROLL_FRICTION;
            return true;
        }else {
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-900),QString("cannot slide to pos").toLatin1(),0,0,200);
            // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-1100),QString("dist:%1 slide:%2 roll:%3").arg(targetDist).arg(slideDist).arg(rollDist).toLatin1(),0,0,200);
            return false;
        }
    }
}

double CBallModelV2::flatMoveDist(const CVector initVel, const double time){
    double moveDist = 0;
    double velMod = initVel.mod();
    if(isRolling){
        double rolltime = velMod / ROLL_FRICTION;
        if(time > rolltime) return velMod*velMod / 2 / ROLL_FRICTION;
        else return velMod * time - 0.5 * ROLL_FRICTION * time * time;
    }else{
        double cvel = (5*initVel.mod() - 2*initW*PARAM::Field::BALL_SIZE/1000)/7;
        double rollDist = pow(cvel,2) /2 / ROLL_FRICTION;
        double slideDist = (pow(velMod,2) - pow(cvel,2)) /2 / SLIDE_FRICTION;
        if(time < (velMod-cvel) / SLIDE_FRICTION) return velMod * time - 0.5 * SLIDE_FRICTION * time * time;
        else if(time < (velMod-cvel) / SLIDE_FRICTION + cvel / ROLL_FRICTION) return slideDist + cvel * (time - (velMod-cvel) / SLIDE_FRICTION) - 0.5 * ROLL_FRICTION * (time - (velMod-cvel) / SLIDE_FRICTION) * (time - (velMod-cvel) / SLIDE_FRICTION);
        else return slideDist + rollDist;
    }
}

double CBallModelV2::flatMoveVel(const double initVel, const double time){
    double moveDist = 0;
    double velMod = initVel;
    if(isRolling){
        double rolltime = velMod / ROLL_FRICTION;
        if(time > rolltime) return 0;
        else return velMod - ROLL_FRICTION * time;
    }else{
        double cvel = (5*initVel - 2*initW*PARAM::Field::BALL_SIZE/1000)/7;
        double rollDist = pow(cvel,2) /2 / ROLL_FRICTION;
        double slideDist = (pow(velMod,2) - pow(cvel,2)) /2 / SLIDE_FRICTION;
        if(time < (velMod-cvel) / SLIDE_FRICTION) return velMod - SLIDE_FRICTION * time;
        else if(time < (velMod-cvel) / SLIDE_FRICTION + cvel / ROLL_FRICTION) return cvel - ROLL_FRICTION * (time - (velMod-cvel) / SLIDE_FRICTION);
        else return 0;
    }
}

double CBallModelV2::flatPassVel(const CVisionModule *pVision, CGeoPoint passPos, int receiver, double bufferTime, double angleError){
    double passVel = 0;
    CGeoPoint ballPos = pVision->ball().Pos();
    CVector passLine = passPos - ballPos;
    double distance = ballPos.dist(passPos);
    CGeoPoint abnormalPos1 = ballPos + Utils::Polar2Vector(distance, passLine.dir() + angleError*PARAM::Math::PI/180);
    CGeoPoint abnormalPos2 = ballPos + Utils::Polar2Vector(distance, passLine.dir() - angleError*PARAM::Math::PI/180);
    double abnormalTime = std::max(predictedTime(pVision->ourPlayer(receiver), abnormalPos1), predictedTime(pVision->ourPlayer(receiver), abnormalPos2));
    double predictTime = std::max(predictedTime(pVision->ourPlayer(receiver), passPos), abnormalTime);
    double arriveTime = predictTime + bufferTime;
    arriveTime = std::max(arriveTime, 0.4);
    // double minPassVel = sqrt(ROLL_FRICTION*distance);
    // passVel = std::max((distance + 1/2* ROLL_BALL_ACC * pow(arriveTime, 2))/arriveTime, minPassVel);
    // passVel /= FLAT_ROLL_RATIO;

    double r = PARAM::Field::BALL_SIZE/1000;    //m
    double w0 = DefaultW;
    //保证arriveTime合适
    double vel1 = (arriveTime + w0*r/7/ROLL_FRICTION - 2*w0*r/7/SLIDE_FRICTION)/(2/7/SLIDE_FRICTION + 5/14/ROLL_FRICTION);

    //保证arriveVel合适
    double _a = 12/49/SLIDE_FRICTION + 25/2/98/ROLL_FRICTION;
    double _b = 10*w0*r/49/SLIDE_FRICTION - 5*w0*r/49/ROLL_FRICTION;
    double _c = w0*w0*r*r/49/ROLL_FRICTION - 2*w0*w0*r*r/49/SLIDE_FRICTION - distance;
    double vel2 = (-_b + sqrt(_b*_b - 4*_a*_c)) / 2 / _a;

    passVel = vel1 < vel2 ? vel1 : vel2;
    passVel = std::min(passVel, 5000.0);
    passVel = std::max(passVel, 2000.0);
    double ratio = passVel > 3000 ? 1.0 : (passVel < 2000 ? 1.5 : ((3000 - passVel) / 2000.0 + 1.0));
    passVel *= ratio;

    if(VERBOSE){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,-200),QString("vel1:%1,vel2:%2,finalVel:%3").arg(vel1).arg(vel2).arg(passVel).toLatin1(), COLOR_GREEN);
    }
    return passVel;
}