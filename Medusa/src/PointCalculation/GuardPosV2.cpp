#include <algorithm>
#include "GuardPosV2.h"
#include "SkillUtils.h"
#include "parammanager.h"
#include "BallSpeedModel.h"
#include "DefenceInfo.h"
#include "Global.h"
#include <GDebugEngine.h>
#include <TaskMediator.h>

namespace {
const CGeoPoint GOAL_LEFT = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::GOAL_WIDTH/2);
const CGeoPoint GOAL_RIGHT = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::GOAL_WIDTH/2);
const CGeoPoint GOAL_CENTER = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0);
const CGeoSegment GOAL(GOAL_LEFT, GOAL_RIGHT);

const double BUFFER = PARAM::Field::BALL_SIZE+PARAM::Vehicle::V2::PLAYER_SIZE*0.5;
const double BLOCK = PARAM::Vehicle::V2::PLAYER_SIZE*sqrt(2);
const double GUARD_Y = PARAM::Vehicle::V2::PLAYER_SIZE;
const CGeoPoint PENALTY_RIGHT_UP(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH+BUFFER, PARAM::Field::PENALTY_AREA_WIDTH/2+BUFFER);
const CGeoPoint PENALTY_RIGHT_DOWN(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH+BUFFER, -PARAM::Field::PENALTY_AREA_WIDTH/2-BUFFER);
const CGeoPoint PENALTY_LEFT_UP(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2+BUFFER);
const CGeoPoint PENALTY_LEFT_DOWN(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PENALTY_AREA_WIDTH/2-BUFFER);

//const CGeoSegment PENALTY_RIGHT_LEFT(PENALTY_RIGHT_DOWN, PENALTY_RIGHT_UP+CVector(0, BUFFER));
//const CGeoSegment PENALTY_DOWN_LEFT(PENALTY_RIGHT_DOWN+CVector(BUFFER, 0), PENALTY_LEFT_DOWN+CVector(-BUFFER*5, 0));
//const CGeoSegment PENALTY_UP_LEFT(PENALTY_RIGHT_UP, PENALTY_LEFT_UP+CVector(-BUFFER*2, 0));

//const CGeoSegment PENALTY_RIGHT_RIGHT(PENALTY_RIGHT_DOWN+CVector(0, -BUFFER), PENALTY_RIGHT_UP);
//const CGeoSegment PENALTY_DOWN_RIGHT(PENALTY_RIGHT_DOWN, PENALTY_LEFT_DOWN+CVector(-BUFFER*2, 0));
//const CGeoSegment PENALTY_UP_RIGHT(PENALTY_RIGHT_UP+CVector(BUFFER, 0), PENALTY_LEFT_UP+CVector(-BUFFER*5, 0));

const CGeoSegment PENALTY_FRONT(PENALTY_RIGHT_UP+CVector(BLOCK, 0), PENALTY_RIGHT_DOWN+CVector(BLOCK, 0));
const CGeoSegment PENALTY_UP(PENALTY_LEFT_UP+CVector(0, BLOCK), PENALTY_RIGHT_UP+CVector(0, BLOCK));
const CGeoSegment PENALTY_DOWN(PENALTY_RIGHT_DOWN+CVector(0, -BLOCK), PENALTY_LEFT_DOWN+CVector(0, -BLOCK));
const CGeoCirlce PENALTY_UP_CIRCLE(PENALTY_RIGHT_UP, PARAM::Vehicle::V2::PLAYER_SIZE*sqrt(2));
const CGeoCirlce PENALTY_DOWN_CIRCLE(PENALTY_RIGHT_DOWN, PARAM::Vehicle::V2::PLAYER_SIZE*sqrt(2));

bool DEBUG = false;

CGeoRectangle guardMoveRec(PENALTY_LEFT_UP+CVector(-BUFFER*2, 0), PENALTY_RIGHT_DOWN);

CGeoPoint leftGuardPos(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH+BUFFER, PARAM::Vehicle::V2::PLAYER_SIZE);
CGeoPoint rightGuardPos(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH+BUFFER, PARAM::Vehicle::V2::PLAYER_SIZE);

int leftGuardNum;
int rightGuardNum;
int centerGuardTotal;

bool compairBackPos(CGeoPoint p1, CGeoPoint p2){
    if(p1.y() > PENALTY_RIGHT_UP.y() - BUFFER){
        if(p2.y() >= PENALTY_RIGHT_UP.y() - BUFFER && p1.x() < p2.x()) return true;
        if(p2.y() < PENALTY_RIGHT_UP.y() - BUFFER) return true;
    }
    if(p1.y() <= PENALTY_RIGHT_UP.y() - BUFFER && p1.y() > PENALTY_RIGHT_DOWN.y()){
        if(p1.y() > p2.y()) return true;
    }
    if(p1.y() <= PENALTY_RIGHT_DOWN.y()){
        if(p2.y() <= PENALTY_RIGHT_DOWN.y() && p1.x()> p2.x()) return true;
    }
    return false;
}

bool compairBackPair(pair<int, CGeoPoint> p1, pair<int, CGeoPoint> p2){
    return compairBackPos(p1.second, p2.second);
}

CGeoPoint fixShootPos(CGeoSegment ball_line, CGeoPoint shootPos){
    CGeoPoint goalPos = ball_line.segmentsIntersectPoint(GOAL);
    if (ball_line.IsSegmentsIntersect(PENALTY_DOWN))
        shootPos = ball_line.segmentsIntersectPoint(PENALTY_DOWN);
    else if(ball_line.IsSegmentsIntersect(PENALTY_FRONT))
        shootPos = ball_line.segmentsIntersectPoint(PENALTY_FRONT);
    else if(ball_line.IsSegmentsIntersect(PENALTY_UP))
        shootPos = ball_line.segmentsIntersectPoint(PENALTY_UP);
    else {
        CGeoLineCircleIntersection inter = shootPos.y()>0? CGeoLineCircleIntersection(ball_line, PENALTY_UP_CIRCLE): CGeoLineCircleIntersection(ball_line, PENALTY_DOWN_CIRCLE);;
        shootPos = shootPos.dist(inter.point1()) > shootPos.dist(inter.point2())? inter.point2():inter.point1();
    }

    shootPos = shootPos + (shootPos - goalPos).unit() * 2000;
    return shootPos;
}

}

CGuardPosV2::CGuardPosV2() : _cycle(-1) {
    ZSS::ZParamManager::instance()->loadParam(DEBUG,"Debug/SiuuuBack", false);
    ZSS::ZParamManager::instance()->loadParam(centerGuardTotal, "ZBack/centerGuardTotal", 2);
}

bool CGuardPosV2::isGateBack(int index){
    if(index == leftGuardNum) return true;
    if(index == rightGuardNum) return true;
    return false;
}

void CGuardPosV2::updateVision(const CVisionModule* pVision, int totalGuardNum) {
    if (pVision->getCycle() != _cycle || totalGuardNum != _totalGuardNum) {
        updated = false;
        _totalGuardNum = totalGuardNum;
        _cycle = pVision->getCycle();
        _backPosVector.clear();
        std::fill_n(_backPos, PARAM::ROBOTNUM, CGeoPoint());
        generateGatePos(pVision);

        int remainGuard = _totalGuardNum-2-centerGuardTotal;
        if(centerGuardTotal > 0){
            generateCenterPos(leftGuardPos, rightGuardPos, centerGuardTotal);
        }
        _backPosVector.push_back(leftGuardPos);
        _backPosVector.push_back(rightGuardPos);
        std::sort(_backPosVector.begin(), _backPosVector.end(), compairBackPos);
        for(int i=0; i<remainGuard; i++) {
            int OppoNum = DefenceSquence::Instance()->getDangerNum(i);
            CGeoPoint shootPos = vision->theirPlayer(OppoNum).Pos();
            if(!Utils::IsInField(shootPos, -PARAM::Vehicle::V2::PLAYER_SIZE*8)){
                shootPos = CGeoPoint(0, 0);
            }
            CGeoPoint leftPos, rightPos;
            generateGuardPos(shootPos, leftPos, rightPos);
            CGeoPoint finalPos = leftPos;
            checkValid(finalPos);
            _backPosVector.push_back(finalPos);
        }
    }
}

void CGuardPosV2::generateCenterPos(CGeoPoint& leftPos, CGeoPoint& rightPos, int centerNum){
    double dist = PARAM::Vehicle::V2::PLAYER_SIZE*2 + PARAM::Field::BALL_SIZE*2;
    CGeoPoint center = leftPos + (rightPos - leftPos) * 0.5;
    if(center.y() > 0) {
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 0), QString("2").toLatin1());
        for(int i=0; i<centerNum; i++) {
            CGeoPoint basePoint;
            NextPos(leftPos, basePoint, (i+1) * dist, false);
            _backPosVector.push_back(basePoint);
        }
        NextPos(leftPos, rightGuardPos, (centerNum+1) * dist, false);
    }
    else {
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 0), QString("3").toLatin1());
        for(int i=0; i<centerNum; i++) {
            CGeoPoint basePoint;
            NextPos(rightPos, basePoint, (i+1) * dist, true);
            _backPosVector.push_back(basePoint);
        }
        NextPos(rightPos, leftGuardPos, (centerNum+1) * dist, true);
    }
}

void CGuardPosV2::NextPos(CGeoPoint basePos, CGeoPoint& nextPos, double dist, bool moveLeft)
{

    if (dist < 0) dist = PARAM::Vehicle::V2::PLAYER_SIZE*2 + PARAM::Field::BALL_SIZE*2;
//    if (basePos.y() <= PENALTY_RIGHT_UP.y()-PARAM::Vehicle::V2::PLAYER_SIZE && basePos.y() >= PENALTY_RIGHT_DOWN.y()+PARAM::Vehicle::V2::PLAYER_SIZE && basePos.x() > PENALTY_RIGHT_DOWN.x()){
//        nextPos = moveLeft? basePos + CVector(0, dist):basePos + CVector(0, -dist);
//    }
//    else if (basePos.y() > PENALTY_RIGHT_UP.y()-PARAM::Vehicle::V2::PLAYER_SIZE) {
//        if (basePos.x() > PENALTY_RIGHT_UP.x()) {
//            if(moveLeft) nextPos = PENALTY_RIGHT_UP + CVector(-sqrt(pow(dist, 2) - pow(basePos.y() - PENALTY_RIGHT_UP.y(), 2)), BUFFER);
//            else nextPos = basePos + CVector(0, -dist);
//        }
//        else if (basePos.x() >= PENALTY_LEFT_UP.x()+PARAM::Vehicle::V2::PLAYER_SIZE) {
//            nextPos = moveLeft? basePos + CVector(-dist, 0):basePos + CVector(dist, 0);
//        }
//        else {
//            if(moveLeft) nextPos = basePos + CVector(0, dist);
//            else nextPos = basePos + CVector(dist, 0);
//        }
//    }
//    else {
//        if (basePos.x() > PENALTY_RIGHT_DOWN.x()) {
//            if(moveLeft) nextPos = basePos + CVector(0, dist);
//            else  nextPos = PENALTY_RIGHT_DOWN + CVector(-sqrt(pow(dist, 2) - pow(basePos.y() - PENALTY_RIGHT_DOWN.y(), 2)), -BUFFER);
//        }
//        else if (basePos.x() >= PENALTY_LEFT_DOWN.x()+PARAM::Vehicle::V2::PLAYER_SIZE) {
//            nextPos = moveLeft? basePos + CVector(dist, 0):basePos + CVector(-dist, 0);
//        }
//        else {
//            if(moveLeft) nextPos = basePos + CVector(0, -dist);
//            else nextPos = basePos + CVector(-dist, 0);
//        }
//    }
    bool onCircle = false;
    if (PENALTY_FRONT.IsPointOnLineOnSegment(basePos)){
        nextPos = basePos + (moveLeft? CVector(0, dist):CVector(0, -dist));
        if(!PENALTY_FRONT.IsPointOnLineOnSegment(nextPos)) onCircle = true;
    }
    else if(basePos.y() > 0){
        nextPos = basePos + (moveLeft? CVector(-dist, 0):CVector(dist, 0));
        if(nextPos.x() > PENALTY_UP.end().x()) onCircle = true;
        else if(nextPos.x() < GOAL_LEFT.x()){
            nextPos = basePos + CVector(0, dist);
        }
    }
    else if(basePos.y() <= 0){
        nextPos = basePos + (moveLeft? CVector(dist, 0):CVector(-dist, 0));
        if(nextPos.x() > PENALTY_DOWN.start().x()) onCircle = true;
        else if(nextPos.x() < GOAL_LEFT.x()){
            nextPos = basePos + CVector(0, -dist);
        }
    }

    if(onCircle) {
        double degree = fabs(nextPos.x() - PENALTY_DOWN.start().x()) / PENALTY_UP_CIRCLE.Radius();
        if(degree < M_PI / 2.0){
            CVector P2Center = nextPos.y() > 0? Utils::Polar2Vector(PENALTY_UP_CIRCLE.Radius(), M_PI / 2.0 - degree):Utils::Polar2Vector(PENALTY_UP_CIRCLE.Radius(), - M_PI / 2.0 + degree);
            nextPos = nextPos.y() > 0? PENALTY_UP_CIRCLE.Center() + P2Center:PENALTY_DOWN_CIRCLE.Center() + P2Center;
        }
        else{
            double dy = fabs(nextPos.x() - PENALTY_DOWN.start().x()) - (PENALTY_UP_CIRCLE.Radius() * M_PI / 2.0);
            nextPos = nextPos.y() > 0? PENALTY_FRONT.start() + CVector(0, -dy):PENALTY_FRONT.end() + CVector(0, dy);
        }
    }
}

void CGuardPosV2::checkValid(CGeoPoint& guardPos) {
//    CGeoSegment GuardLine(leftGuardPos, rightGuardPos);
    int move2left = 1;
    if((compairBackPos(guardPos, leftGuardPos)+compairBackPos(guardPos, rightGuardPos)) == 1){
        move2left = guardPos.dist(leftGuardPos) < guardPos.dist(rightGuardPos)? 1:0;
        NextPos(leftGuardPos, guardPos, -1, move2left);
    }
    for(auto p:_backPosVector) {
        if(p.dist(guardPos) < PARAM::Vehicle::V2::PLAYER_SIZE*2) {
            move2left = compairBackPos(guardPos, leftGuardPos);
            NextPos(p, guardPos, -1, move2left);
        }
    }
}

CGeoPoint CGuardPosV2::backPos(int index) {
    CGeoPoint result = _backPosVector[index];
//    double dist = _backPosVector[0].dist(vision->ourPlayer(index).Pos());
//    for(auto p:_backPosVector){
//        if(p.dist(vision->ourPlayer(index).Pos()) < dist){
//            dist = p.dist(vision->ourPlayer(index).Pos());
//            result = p;
//        }
//    }
    return result;
}

CGeoPoint CGuardPosV2::backPosVec(int index) {
    if (!updated) {
        updated = true;
        // get all backs
        vector<pair<int, CGeoPoint>> backSequence;
        for(int i=0; i<PARAM::ROBOTNUM; i++) {
            if(TaskMediator::Instance()->isBack(i)) {
                CGeoLine me2goal(vision->ourPlayer(i).Pos(), GOAL_CENTER);
                CGeoLineRectangleIntersection intersecMiddle(me2goal, guardMoveRec);
                double dist1 = vision->ourPlayer(i).Pos().dist(intersecMiddle.point1());
                double dist2 = vision->ourPlayer(i).Pos().dist(intersecMiddle.point2());
                CGeoPoint intersecPos = dist1 < dist2 ? intersecMiddle.point1() : intersecMiddle.point2();
                backSequence.push_back(pair<int, CGeoPoint>(i, intersecPos));
            }
        }
        std::sort(_backPosVector.begin(), _backPosVector.end(), compairBackPos);
        std::sort(backSequence.begin(), backSequence.end(), compairBackPair);
        for(int i=0; i<backSequence.size(); i++){
            _backPos[backSequence[i].first] = _backPosVector[i];
            if(_backPosVector[i] == leftGuardPos) leftGuardNum = backSequence[i].first;
            if(_backPosVector[i] == rightGuardPos) rightGuardNum = backSequence[i].first;
        }
        // missing back
        double distLeft = vision->ourPlayer(leftGuardNum).Pos().dist(leftGuardPos);
        double distRight = vision->ourPlayer(rightGuardNum).Pos().dist(rightGuardPos);
        bool changeLeft = distLeft > PARAM::Vehicle::V2::PLAYER_SIZE*2;
        bool changeRight = distRight > PARAM::Vehicle::V2::PLAYER_SIZE*2;
        _missingBack = changeLeft + changeRight;
//        if (changeLeft || changeRight){
//            for(auto p:backSequence){
//                if((p.first == leftGuardNum && changeLeft) || (p.first == rightGuardNum && changeRight)) continue;
//                if(changeLeft && ){

//                }
//            }
//        }
//        if (distRight > PARAM::Vehicle::V2::PLAYER_SIZE*4){
//            distRight = rightGuardPos.dist(vision->ourPlayer(leftGuardNum).Pos());
//            for(auto p:backSequence){
//                if(p.first == leftGuardNum || p.first == rightGuardNum) continue;
//                if(rightGuardPos.dist(vision->ourPlayer(p.first).Pos()) < distLeft){
//                    _backPos[rightGuardNum] = _backPos[p.first];
//                    _backPos[p.first] = rightGuardPos;
//                    rightGuardNum = p.first;
//                    distRight = rightGuardPos.dist(vision->ourPlayer(p.first).Pos());
//                    changeRight = true;
//                }
//            }
//        }
        if (DEBUG) {
            for(int i=0; i<backSequence.size(); i++) {
                GDebugEngine::Instance()->gui_debug_x(_backPosVector[i]);
                GDebugEngine::Instance()->gui_debug_msg(backSequence[i].second+CVector(-100, 0), QString("'%1").arg(i).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000, 0)+CVector(0, -100 * i), QString("'%1, %2, %3")
                                                        .arg(backSequence[i].first)
                                                        .arg(backSequence[i].second.x())
                                                        .arg(backSequence[i].second.y()).toLatin1());
            }
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1000, 1000), QString("LG: %1 CL: %2, RG: %3, CR: %4")
                                                    .arg(leftGuardNum)
                                                    .arg(changeLeft)
                                                    .arg(rightGuardNum)
                                                    .arg(changeRight).toLatin1());
        }
    }
    return _backPos[index];
}

bool CGuardPosV2::isShooting(const CVisionModule* pVision) {
    const MobileVisionT& ball = pVision->ball();
    CGeoSegment ball_line(ball.Pos(), BallSpeedModel::Instance()->posForTime(9999,pVision));
    int holdenemy = ZSkillUtils::instance()->getTheirHoldingPlayer();
    if (holdenemy >= 0) return false;
    if (!ball_line.IsSegmentsIntersect(GOAL)) return false;
    if (ZSkillUtils::instance()->getTheirBestInterTime() < 1.0) return false;
    return true;
}

int CGuardPosV2::isPassing(const CVisionModule* pVision) {
    const MobileVisionT& ball = pVision->ball();
    CGeoSegment ball_line(ball.Pos(), BallSpeedModel::Instance()->posForTime(9999,pVision));
//    for (int i=0; i<PARAM::Field::MAX_PLAYER)
    if (ball_line.IsSegmentsIntersect(GOAL)) return false;
    if (ZSkillUtils::instance()->getTheirBestInterTime() < 1.0) return false;
    return true;
}

void CGuardPosV2::generateGuardPos(CGeoSegment leftshoot, CGeoSegment rightshoot, CGeoPoint& leftPos, CGeoPoint& rightPos) {
    if(leftshoot.IsSegmentsIntersect(PENALTY_DOWN)) {
        leftPos = leftshoot.segmentsIntersectPoint(PENALTY_DOWN);
        double dir = atan2(leftshoot.start().y()-leftshoot.end().y(), leftshoot.start().x()-leftshoot.end().x());
        double diffx = fabs(GUARD_Y / sin(dir));
        leftPos = leftPos + CVector(diffx, 0);
    }
    else if (leftshoot.IsSegmentsIntersect(PENALTY_FRONT)) {
        leftPos = leftshoot.segmentsIntersectPoint(PENALTY_FRONT);
        double dir = atan2(leftshoot.start().x()-leftshoot.end().x(), fabs(leftshoot.start().y()-leftshoot.end().y()));
        double diffy = fabs(GUARD_Y / sin(dir));
        leftPos = leftPos + CVector(0, -diffy);
    }
    else if(leftshoot.IsSegmentsIntersect(PENALTY_UP)) {
        leftPos = leftshoot.segmentsIntersectPoint(PENALTY_UP);
        double dir = atan2(leftshoot.start().y()-leftshoot.end().y(), leftshoot.start().x()-leftshoot.end().x());
        double diffx = fabs(GUARD_Y / sin(dir));
        leftPos = leftPos + CVector(diffx, 0);
    }
    else if(leftshoot.start().x() > GOAL_LEFT.x()){
        CGeoLineCircleIntersection inter = leftshoot.start().y()>0? CGeoLineCircleIntersection(leftshoot, PENALTY_UP_CIRCLE): CGeoLineCircleIntersection(leftshoot, PENALTY_DOWN_CIRCLE);
        leftPos = leftshoot.start().dist(inter.point1()) > leftshoot.start().dist(inter.point2())? inter.point2():inter.point1();
    }
    else {
        leftPos = CGeoPoint(GOAL_LEFT.x(), leftshoot.start().y()>0? PENALTY_UP.start().y():PENALTY_DOWN.start().y());
    }

    if(rightshoot.IsSegmentsIntersect(PENALTY_UP)) {
        rightPos = rightshoot.segmentsIntersectPoint(PENALTY_UP);
        double dir = atan2(rightshoot.start().y()-rightshoot.end().y(), rightshoot.start().x()-rightshoot.end().x());
        double diffx = fabs(GUARD_Y / sin(dir));
        rightPos = rightPos + CVector(-diffx, 0);
        if(rightPos.x() < leftPos.x()) rightPos.setX(leftPos.x() + 0.1);
    }
    else if (rightshoot.IsSegmentsIntersect(PENALTY_FRONT)) {
        rightPos = rightshoot.segmentsIntersectPoint(PENALTY_FRONT);
        double dir = atan2(rightshoot.start().x()-rightshoot.end().x(), fabs(rightshoot.start().y()-rightshoot.end().y()));
        double diffy = fabs(GUARD_Y / sin(dir));
        rightPos = rightPos + CVector(0, diffy);
    }
    else if(rightshoot.IsSegmentsIntersect(PENALTY_DOWN)) {
        rightPos = rightshoot.segmentsIntersectPoint(PENALTY_DOWN);
        double dir = atan2(fabs(rightshoot.start().y()-rightshoot.end().y()), rightshoot.start().x()-rightshoot.end().x());
        double diffx = fabs(GUARD_Y / sin(dir));
        rightPos = rightPos + CVector(diffx, 0);
    }
    else if(rightshoot.start().x() > GOAL_RIGHT.x()){
        CGeoLineCircleIntersection inter = rightshoot.start().y()>0? CGeoLineCircleIntersection(rightshoot, PENALTY_UP_CIRCLE): CGeoLineCircleIntersection(rightshoot, PENALTY_DOWN_CIRCLE);
        rightPos = rightshoot.start().dist(inter.point1()) > rightshoot.start().dist(inter.point2())? inter.point2():inter.point1();
    }
    else {
        rightPos = CGeoPoint(GOAL_LEFT.x(), leftshoot.start().y()>0? PENALTY_UP.start().y():PENALTY_DOWN.start().y());
    }

    if(rightPos.dist(leftPos) < PARAM::Vehicle::V2::PLAYER_SIZE*2) {
        if(leftshoot.start().y() > 0) rightPos = leftPos + (rightPos - leftPos).unit() * (PARAM::Vehicle::V2::PLAYER_SIZE*2 + PARAM::Field::BALL_SIZE * 0.8);
        else leftPos = rightPos + (leftPos - rightPos).unit() * (PARAM::Vehicle::V2::PLAYER_SIZE*2 + PARAM::Field::BALL_SIZE * 0.8);
    }
}

void CGuardPosV2::generateGuardPos(CGeoPoint shootPos, CGeoPoint& leftPos, CGeoPoint& rightPos) {
    CGeoSegment leftshoot(shootPos, GOAL_LEFT);
    CGeoSegment rightshoot(shootPos, GOAL_RIGHT);

    bool in_penalty = Utils::InOurPenaltyArea(shootPos, BUFFER+BLOCK);
    if(in_penalty){
        leftshoot = CGeoSegment(GOAL_LEFT+(shootPos-GOAL_LEFT).unit()*PARAM::Field::GOAL_WIDTH*3, GOAL_LEFT);
        rightshoot = CGeoSegment(GOAL_RIGHT+(shootPos-GOAL_RIGHT).unit()*PARAM::Field::GOAL_WIDTH*3, GOAL_RIGHT);
    }
    generateGuardPos(leftshoot, rightshoot, leftPos, rightPos);
}

void CGuardPosV2::generateGatePos(const CVisionModule* pVision) {
    const MobileVisionT& ball = pVision->ball();

    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    bool _ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");

    int bestenemy = ZSkillUtils::instance()->getTheirBestPlayer();
    int holdenemy = ZSkillUtils::instance()->getTheirHoldingPlayer();
    CGeoPoint shootPos = ball.Valid() ? ball.Pos() : holdenemy>=0? pVision->theirPlayer(holdenemy).Pos(): pVision->theirPlayer(bestenemy).Pos();
    bool _indirectKick = WorldModel::Instance()->CurrentRefereeMsg() == "TheirIndirectKick" && ball.Pos().x() < -PARAM::Field::PITCH_LENGTH / 2.0 + (PARAM::Field::PENALTY_AREA_DEPTH * 2.0) && fabs(ball.Pos().y()) > PARAM::Field::PITCH_WIDTH / 2.0 - 1500.0;

    if (_ourBall) {
        shootPos = ball.Pos();
    }
    if(_indirectKick) {
        shootPos = CGeoPoint(0, 0);
    }
    CGeoSegment ball_line(ball.Pos(), BallSpeedModel::Instance()->posForTime(9999,pVision));

    bool isShoot = isShooting(pVision);

    if (DEBUG) {
        GDebugEngine::Instance()->gui_debug_msg(ball.Pos(), QString("theirInterTime:%1, %2").arg(ZSkillUtils::instance()->getTheirBestInterTime()).arg(isShoot).toLatin1());
        GDebugEngine::Instance()->gui_debug_arc(PENALTY_LEFT_UP, PENALTY_RIGHT_DOWN, 0, 360);
    }

    if(isShoot && ball.Pos().dist(GOAL_CENTER) < PARAM::Field::PENALTY_AREA_DEPTH * 2.5 && centerGuardTotal < 1) {
        bool leftBlock = ball_line.dist2Point(pVision->ourPlayer(leftGuardNum).Pos()) < PARAM::Vehicle::V2::PLAYER_SIZE*2;
        bool rightBlock = ball_line.dist2Point(pVision->ourPlayer(rightGuardNum).Pos()) < PARAM::Vehicle::V2::PLAYER_SIZE*2;
        CGeoSegment leftshoot(shootPos, GOAL_LEFT);
        CGeoSegment rightshoot(shootPos, GOAL_RIGHT);
        CGeoPoint fixedShootPos = fixShootPos(ball_line, shootPos);
        if(leftBlock&&rightBlock){
            if(shootPos.dist(pVision->ourPlayer(leftGuardNum).Pos()) < shootPos.dist(pVision->ourPlayer(rightGuardNum).Pos())) leftBlock=false;
            else rightBlock=false;
        }
        if(leftBlock){
            leftshoot = CGeoSegment(shootPos, ball_line.segmentsIntersectPoint(GOAL));
            rightshoot = CGeoSegment(fixedShootPos, GOAL_RIGHT);
            generateGuardPos(leftshoot, rightshoot, leftGuardPos, rightGuardPos);
            shootPos = fixedShootPos;
        }
        else if(rightBlock){
            leftshoot = CGeoSegment(fixedShootPos, GOAL_LEFT);
            rightshoot = CGeoSegment(shootPos, ball_line.segmentsIntersectPoint(GOAL));
            generateGuardPos(leftshoot, rightshoot, leftGuardPos, rightGuardPos);
            shootPos = fixedShootPos;
        }
        else{
            CGeoSegment leftshoot(fixedShootPos, GOAL_LEFT);
            CGeoSegment rightshoot(fixedShootPos, GOAL_RIGHT);
            generateGuardPos(leftshoot, rightshoot, leftGuardPos, rightGuardPos);
            shootPos = fixedShootPos;
        }
        if(DEBUG) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3000), QString("leftBlock: %1, rightBlock: %2").arg(leftBlock).arg(rightBlock).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3500), QString("LGdist: %1, RGdist: %2")
                                                    .arg(ball_line.dist2Point(pVision->ourPlayer(leftGuardNum).Pos()))
                                                    .arg(ball_line.dist2Point(pVision->ourPlayer(rightGuardNum).Pos())).toLatin1());
        }
    }
    else{
        generateGuardPos(shootPos, leftGuardPos, rightGuardPos);
    }

    if(DEBUG) {
        GDebugEngine::Instance()->gui_debug_line(shootPos, GOAL_LEFT);
        GDebugEngine::Instance()->gui_debug_line(shootPos, GOAL_RIGHT);
        GDebugEngine::Instance()->gui_debug_arc(PENALTY_DOWN_CIRCLE.Center(), PENALTY_DOWN_CIRCLE.Radius(), 0, 360);
        GDebugEngine::Instance()->gui_debug_arc(PENALTY_UP_CIRCLE.Center(), PENALTY_UP_CIRCLE.Radius(), 0, 360);
        GDebugEngine::Instance()->gui_debug_line(PENALTY_UP.start(), PENALTY_UP.end());
        GDebugEngine::Instance()->gui_debug_line(PENALTY_DOWN.start(), PENALTY_DOWN.end());
        GDebugEngine::Instance()->gui_debug_line(PENALTY_FRONT.start(), PENALTY_FRONT.end());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1000,0), QString("shooting: %1").arg(isShoot).toLatin1());
        GDebugEngine::Instance()->gui_debug_x(leftGuardPos);
        GDebugEngine::Instance()->gui_debug_x(rightGuardPos);
    }
}