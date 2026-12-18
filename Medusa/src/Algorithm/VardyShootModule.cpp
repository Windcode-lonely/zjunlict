#include "VardyShootModule.h"
#include <ShootRangeList.h>
#include <RobotSensor.h>
#include "BallStatus.h"
#include "GDebugEngine.h"
#include "Compensate.h"
#include<fstream>
#include<sstream>
#include "Global.h"
#include "parammanager.h"
#include "kickregulation.h"
#include "SkillUtils.h"
#include "staticparams.h"
#include "TaskMediator.h"                                   
#include "areadividing.h"
#include "geometry.h"
#include<vector>
#include "messidecisionnew."

VShootModule::VShootModule()
    :canShoot(false)
    ,canShootNow(false)
    ,canLongShoot(false)
    ,canTargetShoot(false)
    ,canEnemyShoot(false)
    ,LongShootBuffer(200)
    ,enemyShootBuffer(500)
    ,shootTarget(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0))
    ,leaderShootState(None)
    ,MaxLongShootDistance(5500)
    ,MinLongShootDistance(4500)
{}

VShootModule::~VShootModule()
{}

void VShootModule::reset()
{
    canShoot = false;
    canShootNow = false;
    canLongShoot = false;
    canTargetShoot = false;
    canEnemyShoot = false;
    shootTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
    leaderShootState = None;
}

bool VShootModule::theyCanShoot(const CVisionModule *pVision, const CGeoPoint &shootPos, const double &buffer)
{
    CGeoPoint startPos;
    if (std::abs(shootPos.x()) < -16000) {
        startPos = pVision->ball().Pos();
    }else {
        startPos = shootPos;
    }
    const CGeoPoint leftPost(-PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2);
    const CGeoPoint rightPost(-PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
    const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
    const double leftPostAngle = (leftPost - startPos).dir();   //vector.dir()都是弧度制
    const double rightPostAngle = (rightPost - startPos).dir();
    const CVector leftPostVel = Utils::Polar2Vector(6500, leftPostAngle);
    const CVector rightPostVel = Utils::Polar2Vector(6500, rightPostAngle);
    const double AngleRange = abs(leftPostAngle - rightPostAngle);
    if(AngleRange < 4 * PARAM::Math::PI / 180)
        return false;
    double ballMoveTime = 0;
    bool leftCanInter = false;
    bool rightCanInter = false;
    while (true) {
        double oneInterTime = 9999;
        ballMoveTime += 0.1;
        CGeoPoint ballPos1 = BallModel::instance()->flatPos(shootPos, leftPostVel, ballMoveTime);
        CGeoPoint ballPos2 = BallModel::instance()->flatPos(shootPos, rightPostVel, ballMoveTime);
        double ballMoveDist = BallModel::instance()->flatMoveDist(leftPostVel, ballMoveTime);
        double ballVel = BallModel::instance()->flatMoveVel(6500, ballMoveTime);
        //截球点坐标
        ballPos1 = shootPos + Utils::Polar2Vector(ballMoveDist, leftPostAngle);
        ballPos2 = shootPos + Utils::Polar2Vector(ballMoveDist, rightPostAngle);
        //已经进球
        if (!Utils::IsInField(ballPos1) || !Utils::IsInField(ballPos2)) {
            return true;
        }
        CVector adjustDir1 = pVision->ourPlayer(TaskMediator::Instance()->goalie()).Pos() - ballPos1;
        CVector adjustDir2 = pVision->ourPlayer(TaskMediator::Instance()->goalie()).Pos() - ballPos2;
        CGeoPoint testPoint1 = ballPos1 + Utils::Polar2Vector(50, adjustDir1.dir());
        CGeoPoint testPoint2 = ballPos2 + Utils::Polar2Vector(50, adjustDir2.dir());
        double interTime1 = predictedTime(pVision->ourPlayer(TaskMediator::Instance()->goalie()), testPoint1);
        double interTime2 = predictedTime(pVision->ourPlayer(TaskMediator::Instance()->goalie()), testPoint2);
        if(interTime1 - ballMoveTime < buffer)
            leftCanInter = true;
        if(interTime2 - ballMoveTime < buffer)
            rightCanInter = true;
        if(leftCanInter && rightCanInter)
            return false;
    }
}


void VShootModule::generateShootDecision(const CVisionModule *pVision, CGeoPoint leaderPos){

    reset();

    generateShootInfo(pVision, leaderPos);

    judgeShooting(pVision, leaderPos);

}

void VShootModule::generateShootInfo(const CVisionModule *pVision, CGeoPoint leaderPos){
    
    //JudgeLongShoot

    //JudgeTargetShoot

    //JudgeEnemyShoot

    // Judge shoot state

    // generate shoot target

}


void VShootModule::JudgeShooting(const CVisionModule * pVision, CGeoPoint leaderPos){

}

void VShootModule::JudgeLongShoot(const CVisionModule * pVision, CGeoPoint leaderPos){
    if(leaderPos.x() < = 0 || leaderPos.x() > PARAM::Field::PITCH_LENGTH / 3 || fabs(leaderPos.y()) <= PARAM::Field::GOAL_WIDTH / 2 || fabs(leaderPos.y()) >= PARAM::Field::PITCH_WIDTH / 2  - 200){
        canLongShoot = false;
        return;
    }
    CGeoPoint target1 = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
    CGeoPoint target2 = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2);
    double dist1;
    double dist2;   
    dist1 = (leaderPos - target1).mod();
    dist2 = (leaderPos - target2).mod();
    CGeoLine line1 = CGeoLine(leaderPos, target1);
    CGeoLine line2 = CGeoLine(leaderPos, target2);
    if(dist1 > MaxLongShootDistance && dist2 > MaxLongShootDistance){
        canLongShoot = false;
        return;
    }
    double dist = 600;

}

void VShootModule::JudgeTargetShoot(const CVisionModule * pVision, CGeoPoint leaderPos){

}

void VShootModule::JudgeEnemyShoot(const CVisionModule * pVision, CGeoPoint leaderPos){

}

void VShootModule::showDebug(){

}

CGeoSector VShootModule::generateShootSector(const CVisionModule *pVision, const CGeoPoint &leaderPos){

}
