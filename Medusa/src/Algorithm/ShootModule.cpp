#include "ShootModule.h"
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
#include <algorithm>
#include <cmath>
#include <vector>
namespace {
    bool FORCE_SHOOT;
    bool AGGRESSIVE_SHOOT;   //zak add: ignore backs and goalkeeper
//    bool VERBOSE_MODE = false;
    bool isDebug = false;
    bool SHOWALLINFOR = false;
    // double compensatevalue[100][50];
}
CShootModule::CShootModule():keepedCanShoot(false),_leaderCanShoot(false),keepedBestTarget(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)),_leaderBestTarget(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)),
keepedTimeDiff(-9999), _leaderTimeDiff(-9999)
{
//    reset();
    ZSS::ZParamManager::instance()->loadParam(FORCE_SHOOT, "Messi/FORCE_SHOOT", false);
    ZSS::ZParamManager::instance()->loadParam(AGGRESSIVE_SHOOT, "Messi/AGGRESSIVE_SHOOT", false);
    // ZSS::ZParamManager::instance()->loadParam(_needBallVel, "Shoot/FlatKickMax", 6300.0);
    ZSS::ZParamManager::instance()->loadParam(minAngle, "Shoot/MinAngle", 4);
    ZSS::ZParamManager::instance()->loadParam(tolerance, "Shoot/Tolerance", 4);    //zak modify: now represent angle tolerance
    ZSS::ZParamManager::instance()->loadParam(stepSize, "Shoot/StepSize", 1);
    ZSS::ZParamManager::instance()->loadParam(responseTime, "Shoot/ResponseTime", 0);
    ZSS::ZParamManager::instance()->loadParam(agressiveresponseTime, "Shoot/AgressiveResponseTime", 0);
    ZSS::ZParamManager::instance()->loadParam(suddenShootTime, "Shoot/SuddenShootTime", 0);
    ZSS::ZParamManager::instance()->loadParam(isDebug, "Shoot/isDebug", false);
    stepSize = stepSize / 180 * PARAM::Math::PI;    //转换为弧度制
    tolerance = tolerance / 180 * PARAM::Math::PI;
    minAngle = minAngle / 180 * PARAM::Math::PI;
 
}



bool CShootModule::theyCanShoot(const CVisionModule *pVision, const CGeoPoint &shootPos, const double &buffer)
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

void CShootModule::generateShootInfo(const CVisionModule *pVision)
{
    if(pVision->ball().Pos().dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)) > PARAM::Field::PITCH_LENGTH / 2.0){
        keepedCanShoot = false;
        keepedBestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
        keepedTimeDiff = -9999;
    }
    else
        calculateTime(pVision, false);
    if(MessiDecisionNew::Instance()->getLeaderPos().dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)) > PARAM::Field::PITCH_LENGTH / 2.0){
        _leaderCanShoot = false;
        _leaderBestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
        _leaderTimeDiff = -9999;
    }
    else
        calculateTime(pVision, true);
    
    // 只剩不多于1辆进攻车时，强开射门.
    if (FORCE_SHOOT && pVision->getValidNum() <= 2)
        keepedCanShoot = _leaderCanShoot = true;
}

bool CShootModule::canShootFrom(const CVisionModule *pVision, const CGeoPoint &shootPos, double &interTime)
{
    interTime = calculateTime(pVision, false, shootPos);
    return interTime > 0;
}

double CShootModule::calculateTime(const CVisionModule *pVision, const bool isLeader, const CGeoPoint &shootPos)
{
    // 标记是否从指定点计算
    bool fromPos = false;
    // 计算起点：如果是主控车用主控车位置，否则用球的位置，如果球无效则用主控车位置+一个向量
    CGeoPoint startPos = isLeader ? MessiDecisionNew::Instance()->getLeaderPos() : pVision->ball().Valid() ? 
            pVision->ball().Pos() : MessiDecisionNew::Instance()->getLeaderPos() + Utils::Polar2Vector(100, pVision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Dir());
    // 如果传入的shootPos在场地内，则用shootPos作为起点
    if(Utils::IsInField(shootPos))  //to reuse the function for calculation from a given shootPos
    {
        startPos = shootPos;
        fromPos = true;
    }
    // 默认目标点为球门中点
    CGeoPoint bestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
    // 左右门柱
    const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2); // 左门柱
    const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2); // 右门柱
    // 球门底线
    const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
    // 计算起点到左右门柱的角度（弧度制）
    const double leftPostAngle = (leftPost - startPos).dir();   //vector.dir()都是弧度制
    const double rightPostAngle = (rightPost - startPos).dir();
    // 判断是否在禁区内，决定响应时间
    const double responsetime = Utils::InTheirPenaltyArea(startPos, 800) ? agressiveresponseTime : responseTime;
    double bestInterTime = -99999;
    double leftAngle, rightAngle;
    // 如果角度范围太小，直接返回不可射门
    if(abs(leftPostAngle - rightPostAngle) < 2 * tolerance)
    {
        if(fromPos)
            return -9999;
        (isLeader ? _leaderCanShoot : keepedCanShoot) = false;
        (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
        (isLeader ? _leaderTimeDiff : keepedTimeDiff) = -9999;
        return -9999;
    }
    // 计算射门角度范围
    if(leftPostAngle > rightPostAngle){
        leftAngle = leftPostAngle - tolerance;
        rightAngle = rightPostAngle + tolerance;
    }
    else{
        leftAngle = leftPostAngle + tolerance;
        rightAngle = rightPostAngle - tolerance;
    }
    const double AngleRange = abs(leftAngle - rightAngle);
    // 如果角度范围小于最小射门角度，尝试用默认目标点判断是否可射门
    if(AngleRange < minAngle)
    {
        if(!ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, bestTarget, bestInterTime, responsetime))
        {
            if(fromPos)
                return -9999;
            (isLeader ? _leaderCanShoot : keepedCanShoot) = false;
            (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
            (isLeader ? _leaderTimeDiff : keepedTimeDiff) = -9999;
            return -9999;
        }
        else
        {
            if(fromPos)
                return bestInterTime;
            (isLeader ? _leaderCanShoot : keepedCanShoot) = true;
            (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
            (isLeader ? _leaderTimeDiff : keepedTimeDiff) = bestInterTime;
            return bestInterTime;
        }
    }
    // 在可射门角度范围内遍历，寻找最佳射门点
    for(int i = 0;  i * stepSize <= AngleRange; i++) {
        double tempDir = leftAngle + (leftAngle > rightAngle ? - i * stepSize : i * stepSize);
        CGeoLine tempLine = CGeoLine(startPos, startPos + Utils::Polar2Vector(10000, tempDir));
        CGeoLineLineIntersection intersect = CGeoLineLineIntersection(tempLine,bottomLine);
        if(intersect.Intersectant()) {
            CGeoPoint tempTarget = intersect.IntersectPoint();
            double interTime;
            ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, tempTarget, interTime, responsetime, AGGRESSIVE_SHOOT?200:-9999);
            if(isDebug && SHOWALLINFOR) {
                GDebugEngine::Instance()->gui_debug_x(tempTarget, COLOR_BLACK);
                GDebugEngine::Instance()->gui_debug_msg(tempTarget, QString("%1").arg(interTime).toLatin1(), COLOR_RED);
            }
            if(interTime > bestInterTime) {
                bestInterTime = interTime;
                bestTarget = tempTarget;
            }
        }
    }
    // 如果是从指定点计算，直接返回最佳时间
    if(fromPos)
        return bestInterTime;
    // 没有可射门点
    if(bestInterTime < 0)
    {
        (isLeader ? _leaderCanShoot : keepedCanShoot) = false;
        (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
        (isLeader ? _leaderTimeDiff : keepedTimeDiff) = -9999;
    }
    else
    {
        double interTime = -9999;
        // 检查之前的最佳目标点是否还可用
        bool oldCanShoot = ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, isLeader ? _leaderBestTarget : keepedBestTarget, interTime, responsetime, AGGRESSIVE_SHOOT?200:-9999);
        if(!oldCanShoot)
            (isLeader ? _leaderTimeDiff : keepedTimeDiff) = -9999;
        (isLeader ? _leaderCanShoot : keepedCanShoot) = true;
        // 如果之前不可射门或新点更优，更新目标点和时间
        if(isLeader ? _leaderTimeDiff : keepedTimeDiff < 0) //newly available spot, update
        {
            (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
            (isLeader ? _leaderTimeDiff : keepedTimeDiff) = bestInterTime;
        }
        else
        {
            if(bestInterTime - (isLeader ? _leaderTimeDiff : keepedTimeDiff) > 0.1)    //new result significantly better than old one, update
            {
                (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
                (isLeader ? _leaderTimeDiff : keepedTimeDiff) = bestInterTime;
            }
            //old spot not available, update
            else if(!oldCanShoot || interTime < 0.05)
            {
                (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
                (isLeader ? _leaderTimeDiff : keepedTimeDiff) = bestInterTime;
            }
        }
    }
    // 调试信息
    if(isDebug)
    {
        GDebugEngine::Instance()->gui_debug_line(startPos, isLeader ? _leaderBestTarget : keepedBestTarget, isLeader ? COLOR_CYAN : COLOR_RED);
        GDebugEngine::Instance()->gui_debug_msg(isLeader ? _leaderBestTarget : keepedBestTarget, QString("%1").arg(isLeader ? _leaderTimeDiff : keepedTimeDiff).toLatin1(), isLeader ? COLOR_CYAN : COLOR_RED);
    }
    return isLeader ? _leaderTimeDiff : keepedTimeDiff;
}

CGeoPoint CShootModule::getCurrentShootPos(const CVisionModule *pVision, const CGeoPoint &pos, const int playerNum)
{
    // check if the player can shoot at current angle
    if(playerNum != -1)
    {
        CGeoSegment ballLine(pos, pos + Utils::Polar2Vector(5000, pVision->ourPlayer(playerNum).Dir()));
        CGeoSegment goalLine(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2));
        CGeoLineLineIntersection goalIntersect = CGeoLineLineIntersection(ballLine, goalLine);
        if(goalIntersect.Intersectant() && goalLine.IsPointOnLineOnSegment(goalIntersect.IntersectPoint()) && ballLine.IsPointOnLineOnSegment(goalIntersect.IntersectPoint()))
        {
            double buffer = 0.0;
            if(!isBlocked(pVision, pos, goalIntersect.IntersectPoint(), buffer))
                return goalIntersect.IntersectPoint();
        }
    }
    // check if any angle is available
    double bestInterTime = -9999;
    CGeoPoint bestTarget(PARAM::Field::PITCH_LENGTH / 2, 0);
    const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2); // 左门柱
    const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2); // 右门柱
    const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
    const double leftPostAngle = (leftPost - pos).dir();   //vector.dir()都是弧度制
    const double rightPostAngle = (rightPost - pos).dir();
    double leftAngle, rightAngle;
    if(leftPostAngle > rightPostAngle){
        leftAngle = leftPostAngle - tolerance;
        rightAngle = rightPostAngle + tolerance;
    }
    else{
        leftAngle = leftPostAngle + tolerance;
        rightAngle = rightPostAngle - tolerance;
    }
    const double AngleRange = abs(leftAngle - rightAngle);
    if(AngleRange < minAngle)
    {
        return CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
    }
    for(int i = 0;  i * stepSize <= AngleRange; i++) {
        double tempDir = leftAngle + (leftAngle > rightAngle ? - i * stepSize : i * stepSize);
        CGeoLine tempLine(pos, pos + Utils::Polar2Vector(10000, tempDir));
        CGeoLineLineIntersection tempIntersect(tempLine, bottomLine);
        CGeoSegment shootLine(pos, tempIntersect.IntersectPoint());
        double interTime = -9999;
        isBlocked(pVision, pos, tempIntersect.IntersectPoint(), interTime);
        if(interTime > bestInterTime) {
            bestInterTime = interTime;
            bestTarget = tempIntersect.IntersectPoint();
        }
    }
    return bestTarget;
}

bool CShootModule::canShootNow(const CVisionModule *pVision, const int &playerNum, double &power, CGeoPoint &target)
{
    double ballDir = 0.0;
    // power = KickRegulation::instance()->predict(playerNum, power, false, ballDir);
    ballDir = KickRegulation::instance()->getBallVel(playerNum, power, ballDir, false);  // new regulation
    CGeoSegment ballLine(pVision->ball().Pos(), pVision->ball().Pos() + Utils::Polar2Vector(5000, ballDir));
    CGeoSegment goalLine(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2));
    CGeoLineLineIntersection goalIntersect(ballLine, goalLine);
    if(goalIntersect.Intersectant() && goalLine.IsPointOnLineOnSegment(goalIntersect.IntersectPoint()) && ballLine.IsPointOnLineOnSegment(goalIntersect.IntersectPoint()))
    {
        double buffer = 0.0;
        const double targetDir = (goalIntersect.IntersectPoint() - pVision->ball().Pos()).dir();
        const double toLeftPostDir = (CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2) - pVision->ball().Pos()).dir();
        const double toRightPostDir = (CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2) - pVision->ball().Pos()).dir();
        const double leftPostAngle = fabs(Utils::Normalize(targetDir - toLeftPostDir));
        const double rightPostAngle = fabs(Utils::Normalize(targetDir - toRightPostDir));
        if(!isBlocked(pVision, pVision->ball().Pos(), goalIntersect.IntersectPoint(), buffer) && buffer > suddenShootTime && 
                leftPostAngle > tolerance && rightPostAngle > tolerance)
        {
            target = goalIntersect.IntersectPoint();
            if(isDebug)
            {
                GDebugEngine::Instance()->gui_debug_line(pVision->ball().Pos(), target, COLOR_PURPLE);
                GDebugEngine::Instance()->gui_debug_msg(target, QString("%1").arg(buffer).toLatin1(), COLOR_PURPLE);
            }
            return true;
        }
    }
    return false;
}

bool CShootModule::isBlocked(const CVisionModule *pVision, const CGeoPoint &shootPos, const CGeoPoint &target, double &buffer)
{
    CGeoSegment shootLine(shootPos, target);
    double bufferTime = 9999;
    // check if any opponent can block the shoot
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
    {
        if(!pVision->theirPlayer(i).Valid())
            continue;

        CGeoPoint interPos = shootLine.projection(pVision->theirPlayer(i).Pos());
        if(shootLine.IsPointOnLineOnSegment(interPos))
        {   
            // directly blocked, can't shoot
            if((interPos - pVision->theirPlayer(i).Pos()).mod() < 1.5 * PARAM::Vehicle::V2::PLAYER_SIZE)
            {
                buffer = -9999;
                return true;
            }
            double interTime = predictedTheirTime(pVision->theirPlayer(i), interPos);
            double ballTime = (interPos - shootPos).mod() / 6300;
            if(interTime - ballTime < bufferTime)
                bufferTime = interTime - ballTime;
        } 
    }
    buffer = bufferTime;
    if(buffer < 0)
        return true;
    return false;
}
