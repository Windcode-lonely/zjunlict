#include "ZMarking.h"
#include <skill/Factory.h>
#include "VisionModule.h"
#include "utils.h"
#include "geometry.h"
#include "defence/DefenceInfo.h"
#include "SkillUtils.h"
#include "TaskMediator.h"
#include "CMmotion.h"
namespace {
    const CGeoPoint LEFT_GOAL_POST(-PARAM::Field::PITCH_LENGTH/2,-PARAM::Field::GOAL_WIDTH/2 - 300);
    const CGeoPoint RIGHT_GOAL_POST(-PARAM::Field::PITCH_LENGTH/2,PARAM::Field::GOAL_WIDTH/2 + 300);
    const CGeoSegment GOAL_LINE(LEFT_GOAL_POST,RIGHT_GOAL_POST);
    bool IF_DEBUG;
    double MAX_ACC;     
    double MAX_VEL;
    bool markingTouchMode;
    bool USE_BLOCK_MARKING;
}

CZMarking::CZMarking(){
    ZSS::ZParamManager::instance()->loadParam(IF_DEBUG, "Debug/ZMarking", true);
    ZSS::ZParamManager::instance()->loadParam(MAX_ACC,"ZMarking/MAX_ACC",600*10);
    ZSS::ZParamManager::instance()->loadParam(MAX_VEL,"ZMarking/MAX_VEL",800*10);
    ZSS::ZParamManager::instance()->loadParam(markingTouchMode,"ZMarking/markingTouchMode",false);
    ZSS::ZParamManager::instance()->loadParam(USE_BLOCK_MARKING, "ZMarking/USE_BLOCK_MARKING", false);
	_lastCycle = 0;
}

void CZMarking::plan(const CVisionModule* pVision){
    if(!USE_BLOCK_MARKING){    
        if ( pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1 ){
            setState(BEGINNING);
        }

        const MobileVisionT& ball = pVision->ball();
        int vecNumber = task().executor;   //我方小车
        int enemyNum = task().ball.Sender;  //敌方
        int pri = task().ball.receiver;
        int flag = task().player.flag;
        bool stop_mode = flag & PlayerStatus::AVOID_STOP_BALL_CIRCLE;
        bool half_field_mode = flag & PlayerStatus::AVOID_HALF_FIELD;
        bool judge_touch_mode = (WorldModel::Instance()->CurrentRefereeMsg() == "GameStop") 
                                ||(WorldModel::Instance()->CurrentRefereeMsg() == "TheirKickOff")
                                ||(WorldModel::Instance()->CurrentRefereeMsg() == "TheirBallPlacement")
                                ||(WorldModel::Instance()->CurrentRefereeMsg() == "TheirIndirectKick")
                                ||(WorldModel::Instance()->CurrentRefereeMsg() == "TheirDirectKick")
                                ||(WorldModel::Instance()->CurrentRefereeMsg() == "OurKickOff")
                                ||(WorldModel::Instance()->CurrentRefereeMsg() == "OurBallPlacement")
                                ||(WorldModel::Instance()->CurrentRefereeMsg() == "OurIndirectKick")
                                ||(WorldModel::Instance()->CurrentRefereeMsg() == "OurDirectKick");
        bool isTouching = enemyTouchCheck(pVision, enemyNum, judge_touch_mode);

        const PlayerVisionT& me = pVision->ourPlayer(vecNumber);
        const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);

        CGeoPoint mePos = me.Pos();	
        CGeoPoint enemyPos = enemy.Pos();
        CGeoPoint markingPos =  ZSkillUtils::instance()->getZMarkingPos(pVision, vecNumber, enemyNum, pri, flag);
        if(markingTouchMode){
            if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2700, 3600), QString("use markingTouchMode").toLatin1(), COLOR_GREEN);
            markingPos = isTouching ? getMarkingTouchPos(pVision, enemyNum) : ZSkillUtils::instance()->getZMarkingPos(pVision, vecNumber, enemyNum, pri, flag);
        }

        // if(IF_DEBUG){
        //     if(isTouching){
        //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ CVector(-100, 0), QString("marking touchenemy %1").arg(enemyNum).toLatin1(),COLOR_GREEN);
        //     }
        //     else{
        //         GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ CVector(-100, 0), QString("marking enemy %1").arg(enemyNum).toLatin1(),COLOR_GREEN);
        //     }
        // }

        double me2ballDir = CVector(ball.Pos() - mePos).dir();
        double me2targetDir = CVector(markingPos - mePos).dir();

        TaskT MarkingTask(task());
        if(stop_mode) MarkingTask.player.flag |= PlayerStatus::AVOID_STOP_BALL_CIRCLE;

        MarkingTask.player.angle = me2ballDir;
        // MarkingTask.player.angle = me2targetDir;

        MarkingTask.player.pos = markingPos;
        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_arc(MarkingTask.player.pos, 180, 0.0f, 360.0f);
        if(half_field_mode) {
            MarkingTask.player.specify_path_plan_area = true;
    //        if(MarkingTask.player.pos.x() > -15) MarkingTask.player.pos.setX(-15);
        }
        if(enemy.Valid()){
            DefenceInfo::Instance()->setMarkList(pVision,vecNumber,enemyNum);
            DefenceInfo::Instance()->setMarkMode(vecNumber,enemyNum,false);
        }

        if(IF_DEBUG && enemy.Valid()){
            GDebugEngine::Instance()->gui_debug_line(enemyPos,MarkingTask.player.pos,COLOR_GRAY);
        }
        CVector enemy2ball = ball.RawPos() - enemy.Pos();
        CVector me2ball = ball.RawPos() - me.RawPos();

        double theta_1 = Utils::Normalize(enemy.Vel().dir() - enemy2ball.dir());//夹角 = 速度线 - 球线
        double enemyVn = enemy.Vel().mod()*sin(theta_1);
        double enemyVt = enemy.Vel().mod()*cos(theta_1);

        double meVn = enemyVn * me2ball.mod() / enemy2ball.mod();
        double meVt = enemyVt * me2ball.mod() / enemy2ball.mod();

        double theta_2 = atan2(meVn, meVt);
        double meVelDir = Utils::Normalize(theta_2 + me2ball.dir());//速度线 = 夹角 + 球线
        double meVelMod = 200*10;//sqrt(meVn*meVn + meVt*meVt);

        if(enemy.Vel().mod() <  50*10) meVelMod = 0;

        //非零速到点防止进入禁区
    //    if(Utils::InOurPenaltyArea(MarkingTask.player.pos + Utils::Polar2Vector(meVelMod/3, meVelDir), PARAM::Vehicle::V2::PLAYER_SIZE) || Utils::InTheirPenaltyArea(MarkingTask.player.pos + Utils::Polar2Vector(meVelMod/3, meVelDir), PARAM::Vehicle::V2::PLAYER_SIZE)) meVelMod = 0;

    //    GDebugEngine::Instance()->gui_debug_line(MarkingTask.player.pos + Utils::Polar2Vector(meVelMod/3, meVelDir), MarkingTask.player.pos, COLOR_ORANGE);
        MarkingTask.player.vel = Utils::Polar2Vector(meVelMod, meVelDir); 
        MarkingTask.player.max_acceleration = MAX_ACC;
        MarkingTask.player.max_deceleration = MAX_ACC;
        MarkingTask.player.max_speed = MAX_VEL;
        if(isTouching && markingTouchMode){
            MarkingTask.player.flag = (flag | PlayerStatus::MIN_DSS);
            // setSubTask(PlayerRole::makeItSimpleGoto(vecNumber, markingPos, me2targetDir, MarkingTask.player.vel, 0, flag));
            // setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(MarkingTask));
            setSubTask(TaskFactoryV2::Instance()->GotoPosition(MarkingTask));
        }
        else{
            MarkingTask.player.flag = (flag | PlayerStatus::ALLOW_DSS);// use DSS add by Wang in 2019.5.29
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(MarkingTask));
            // setSubTask(TaskFactoryV2::Instance()->GotoPosition(MarkingTask));
        }
    }
    else{
        if ( pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1 ){
            setState(BEGINNING);
        }

        const MobileVisionT& ball = pVision->ball();
        int vecNumber = task().executor;
        int enemyNum = task().ball.Sender;
        int flag = task().player.flag;
        bool stop_mode = flag & PlayerStatus::AVOID_STOP_BALL_CIRCLE;
        bool half_field_mode = flag & PlayerStatus::AVOID_HALF_FIELD;

        const PlayerVisionT& me = pVision->ourPlayer(vecNumber);
        const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);
        const CGeoPoint enemyPos = enemy.Pos();
        const double bodyDist = 20 * 10;
        const double safeRadius = 250;

        const CGeoPoint goalCenter(-PARAM::Field::PITCH_LENGTH / 2, 0);
        CGeoPoint interPoint = ZSkillUtils::instance()->getTheirInterPoint(enemyNum);
        CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
        CGeoPoint ballLineProjection = ballLine.projection(enemy.Pos());

        double interDist = interPoint.dist(ball.Pos());
        double projDist = ballLineProjection.dist(ball.Pos());

        CGeoPoint targetPos;
        if(interDist < projDist){
            targetPos = goalCenter;
        }
        else{
            targetPos = ballLineProjection;
        }
        CVector enemy2Goal = targetPos - enemyPos;
        double blockBaseDir = enemy2Goal.mod() > 1.0 ? enemy2Goal.dir() : enemy.Dir();
        CGeoPoint centerPos = enemyPos + Utils::Polar2Vector(bodyDist, blockBaseDir);
        CGeoPoint markingPos = centerPos;

        CVector enemy2MeForBlock = me.Pos() - enemyPos;
        double dAngle = fabs(Utils::Normalize(enemy2MeForBlock.dir() - blockBaseDir));
        bool isBlocked = dAngle < PARAM::Math::PI / 2;

        if(isBlocked) {
            double side = Utils::Normalize((me.Pos() - centerPos).dir() - blockBaseDir) >= 0 ? 1.0 : -1.0;
            double robDir = Utils::Normalize(blockBaseDir + side * PARAM::Math::PI / 4);

            CGeoPoint fallbackPos = centerPos + Utils::Polar2Vector(150, robDir);
            CGeoPoint robTarget = fallbackPos;

            CVector enemy2Me = me.Pos() - enemyPos;
            double dist = enemy2Me.mod();

            if(dist > safeRadius + 1.0) {
                CVector u = enemy2Me / dist;
                CVector perp(-u.y(), u.x());

                double baseLen = safeRadius * safeRadius / dist;
                double sideLen = safeRadius * sqrt(dist * dist - safeRadius * safeRadius) / dist;

                CGeoPoint tanP1 = enemyPos + u * baseLen + perp * sideLen;
                CGeoPoint tanP2 = enemyPos + u * baseLen + perp * (-1 * sideLen);

                CGeoLine tangent1(me.Pos(), tanP1);
                CGeoLine tangent2(me.Pos(), tanP2);
                CGeoLine robRay(centerPos, robDir);

                CGeoPoint inter1 = robRay.Intersection(tangent1);
                CGeoPoint inter2 = robRay.Intersection(tangent2);

                CVector rayUnit = Utils::Polar2Vector(1.0, robDir);

                bool valid1 = inter1.x() > -9000 &&
                            ((inter1 - centerPos) * rayUnit) > 0 &&
                            inter1.dist(enemyPos) > safeRadius - 5;

                bool valid2 = inter2.x() > -9000 &&
                            ((inter2 - centerPos) * rayUnit) > 0 &&
                            inter2.dist(enemyPos) > safeRadius - 5;

                if(valid1 && valid2) {
                    robTarget = inter1.dist(fallbackPos) < inter2.dist(fallbackPos) ? inter1 : inter2;
                } else if(valid1) {
                    robTarget = inter1;
                } else if(valid2) {
                    robTarget = inter2;
                }
            }

            markingPos = robTarget;
        }

        if(!Utils::IsInField(markingPos, PARAM::Vehicle::V2::PLAYER_SIZE)){
            markingPos = Utils::MakeInField(markingPos, PARAM::Vehicle::V2::PLAYER_SIZE);
        }
        if(Utils::InTheirPenaltyArea(markingPos, 2 * PARAM::Vehicle::V2::PLAYER_SIZE)){
            markingPos = Utils::MakeOutOfTheirPenaltyArea(markingPos, 2 * PARAM::Vehicle::V2::PLAYER_SIZE);
        }
        if(Utils::InOurPenaltyArea(markingPos, 2 * PARAM::Vehicle::V2::PLAYER_SIZE)){
            markingPos = Utils::MakeOutOfOurPenaltyArea(markingPos, 2 * PARAM::Vehicle::V2::PLAYER_SIZE);
        }

        TaskT MarkingTask(task());
        if(stop_mode) MarkingTask.player.flag |= PlayerStatus::AVOID_STOP_BALL_CIRCLE;

        MarkingTask.player.pos = markingPos;
        MarkingTask.player.angle = Utils::Normalize((ball.Pos() - markingPos).dir());
        if(IF_DEBUG) GDebugEngine::Instance()->gui_debug_arc(MarkingTask.player.pos, 180, 0.0f, 360.0f);
        if(half_field_mode) {
            MarkingTask.player.specify_path_plan_area = true;
        }
        if(enemy.Valid()){
            DefenceInfo::Instance()->setMarkList(pVision, vecNumber, enemyNum);
            DefenceInfo::Instance()->setMarkMode(vecNumber, enemyNum, false);
        }
        if(IF_DEBUG && enemy.Valid()){
            GDebugEngine::Instance()->gui_debug_line(enemy.Pos(), MarkingTask.player.pos, COLOR_GRAY);
        }

        MarkingTask.player.flag = (flag | PlayerStatus::ALLOW_DSS);
        MarkingTask.player.vel = CVector(0, 0);
        MarkingTask.player.max_acceleration = MAX_ACC;
        MarkingTask.player.max_deceleration = MAX_ACC;
        MarkingTask.player.max_speed = MAX_VEL;
        if((markingPos - me.Pos()).mod() < 1000 && me.Vel().mod() < 1300) {
            setSubTask(PlayerRole::makeItSimpleGoto(vecNumber, MarkingTask.player.pos, MarkingTask.player.angle, MarkingTask.player.flag));
        } else {
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(MarkingTask));
        }
    }
	_lastCycle = pVision->getCycle();
	CStatedTask::plan(pVision);
}


CPlayerCommand* CZMarking::execute(const CVisionModule* pVision){
	if( subTask() ) return subTask()->execute(pVision);
    return nullptr;
}

bool CZMarking::enemyTouchCheck(const CVisionModule *pVision,int enemyNum,bool judge_touch_mode){
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);

    // 1. 检查敌方车有效性和当前状态
    if (!enemy.Valid()) {
        return false;
    }
    if(judge_touch_mode){
        return false;
    }

    // 2. 球运动方向与敌方车位置关系
    CVector ball2enemy = enemy.Pos() - ball.Pos();
    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
    CGeoPoint ballLineProjection = ballLine.projection(enemy.Pos());
    CVector pro2enemy = enemy.Pos() - ballLineProjection;
    if (ball2enemy.mod() > 3000 || pro2enemy.mod() > 200 || ball2enemy.mod() < 300) { 
        return false;
    }

    // 3. 敌方车速需低于阈值
    if (enemy.Vel().mod() > 500) {
        return false;
    }

    // 4. 检查敌方车朝向或预测出球方向
    double enemyDir = enemy.Dir();
    // 4.1 检查是否指向球门
    CGeoLine touchLine(enemy.Pos(), enemy.Dir());
    CGeoLineLineIntersection danger_intersection(touchLine,GOAL_LINE);
    if(danger_intersection.Intersectant()){
        return true;
    }

    // 4.2 检查是否指向接球车
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if (i == enemyNum || !pVision->theirPlayer(i).Valid()) {
            continue;
        }

        const PlayerVisionT& receiver = pVision->theirPlayer(i);
        CVector enemy2receiver = receiver.Pos() - enemy.Pos();
        double receiverDist = enemy2receiver.mod();
        double receiverAngleDiff = fabs(Utils::Normalize(enemyDir - enemy2receiver.dir()));
        double receiverVelAngleDiff = fabs(Utils::Normalize(receiver.Vel().dir() - enemyDir));
        // 接球车在范围内且角度匹配或快速接近
        if((receiverDist < 3000 && receiverAngleDiff < 45 * PARAM::Math::PI / 180) /*&& (receiver.Vel().mod() < 1000 || receiverVelAngleDiff < PARAM::Math::PI / 4)*/){
            return true;
        }     

    }

    return false;
}

CGeoPoint CZMarking::getMarkingTouchPos(const CVisionModule* pVision, int enemyNum){
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);
    CGeoPoint markingPos = ZSkillUtils::instance()->getTheirInterPoint(enemyNum);
    // markingPos = enemy.Pos() + Utils::Polar2Vector(20 * 10, (ball.Pos()- enemy.Pos()).dir());
    markingPos = enemy.Pos() + Utils::Polar2Vector(20 * 10, enemy.Dir());
    if(!Utils::IsInField(markingPos,PARAM::Vehicle::V2::PLAYER_SIZE)){
        Utils::MakeInField(markingPos,PARAM::Vehicle::V2::PLAYER_SIZE);
    }
    if (Utils::InTheirPenaltyArea(markingPos,2*PARAM::Vehicle::V2::PLAYER_SIZE)){
        markingPos = Utils::MakeOutOfTheirPenaltyArea(markingPos,2*PARAM::Vehicle::V2::PLAYER_SIZE);
    }
    if (Utils::InOurPenaltyArea(markingPos,2*PARAM::Vehicle::V2::PLAYER_SIZE)){
        markingPos = Utils::MakeOutOfOurPenaltyArea(markingPos,2*PARAM::Vehicle::V2::PLAYER_SIZE);
    }
    return markingPos;
}
