#include "passposevaluate.h"
#include "staticparams.h"
#include "Global.h"
#include "ShootRangeList.h"
#include "RefereeBoxIf.h"
#include "parammanager.h"
#include "CUDAModule.h"
#include "areadividing.h"
#include <random>
#include "ShootModule.h"
#include "CMmotion.h"
namespace  {
    bool FREE_KICK_DEBUG = false;

    // bool SkillChallenge2023 = false;

    int FREEKICK_RANGE = 4000;

    double BREAKTHROUGH_INCLINATION = 0.0;

    const float minPassDist = 2500;
    const float minchipPassDist = 3000;
    const float maxchipPassDist = 5000;
    const int minSelfPassDist = static_cast<int>(2*PARAM::Vehicle::V2::PLAYER_SIZE);

    // 传球点的参数
    namespace PASS_PARAM {
    const float wDist = 0.25f;             //0.15f;
    // const float wPassLineDist = 0.1;
    const float wAvailableAngle = 0.2;
    const float wTurnAngle = 0.08; //0.15;
    const float wClosestEnemyDist = 0.15f;
    const float wUnderPass = 0;  //0
    const float wPenaltyCorner = 0.05f;
    // const float wPenaltyThreat = 0.08f;
    const float wArcTop = 0.1f;
    }
    namespace PASS_CHIP_PARAM {
        const float wDist = 0.15f;             //0.15f;
        // const float wPassLineDist = 0.1;
        const float wAvailableAngle = 0.2;
        const float wTurnAngle = 0.05; //0.15;
        const float wClosestEnemyDist = 0.1f;
        const float wClosestAllyDist = 0.12f;
        const float wUnderPass = 0;  //0
        const float wPenaltyCorner = 0.05f;
        const float wPenaltyThreat = 0.12f;
        const float wArcTop = 0.1f;
    }
    namespace DIRECT_PASS_PARAM {
        const float wDist = 0.21f;             //0.15f;
        // const float wPassLineDist = 0.1;
        const float wAvailableAngle = 0.2;
        const float wTurnAngle = 0.1; //0.15;
        const float wClosestEnemyDist = 0.2f;
        const float wClosestAllyDist = 0.4f;
        const float wUnderPass = 0;  //0
        const float wPenaltyCorner = 0.05f;
        const float wPenaltyThreat = 0.08f;
        const float wArcTop = 0.2f;
        }
    namespace WEAK_PASS_PARAM {
        const float wDist2Base = 0.175f;             //0.15f;
        const float wTurnAngle = 0.15; //0.1;
        const float wClosestAllyDist = 0.1f;
        // const float wClosestEnemyDist = 0.2f;
        // const float wAreaEnemyNum = 0.2f; 
        // const float wEnemyInterTime = 0.45f;
        const float wTargetAreaThreat = 0.5f;
        const float wDist2SideLine = 0.1f;
        }
    //zak add: fit tiki-taka 2023/4/6
    namespace SUPPORT_PARAM {
    // const float wPassLineDist = 0.3;
    const float wAvailableAngle = 0.3;
    const float wTurnAngle = 0.3;
    const float wNextPassThreat = 0.5;
    const float wClosestEnemyDist = 0.6;
    const float wFrontPass = 0.5;
    }
    // 射门点的参数
    namespace SHOOT_PARAM {
    const float wShootAngle = 0.25f;
    const float wDist = 0.15f;
    const float wRefracAngle = 0.15f;
    const float wAngle2Goal = 0.1f;
    // const float wPassLineDist = 0.05
    const float wAvailableAngle = 0.1f;
    const float wGuardTime = 0.07f;
    const float wClosestEnemyDist = 0.05f;
    const float wFrontPass = 0.05f;
    const float wPassDist = 0.1f;
    }
    // 任意球的参数
    namespace FREE_KICK_PARAM {
    const float wShootAngle = 0.15f;
    const float wClosestEnemyDist = 0.15f;
    const double wDist = 0.25f;
    const float wRefracAngle = 0.2f;
    const double wAngle2Goal = 0.1f;
    const float wGuardTime = 0.1f;
    const float wSector = 0.0f;
    // const float wPassLineDist = 0.8f
    const float wAvailableAngle = 0.0f;
    double min2PenaltyDist = 500;
    }
    // self pass的参数
    namespace SELF_PASS_PARAM {
    const float wDist = 0.2f;
    const float wTurnAngle4SelfPass = 0.1f;
    const float wNextTurnAngle = 0.2f;
    const float wReverseTurn = 0.2f;
    const float wClosestEnemyDist = 0.25f;
    const float wShootAngle = 0.3f;
    const float wGuardTime = 0.07f;
    }
    //wanglijie add 2023/11/25
    namespace TRANSITION_PARAM {
    const double wAreaMatch = 0.4f;
    const double wEnemyNumber = 0.6f;
    const double wBallOut = 0.3f;
    const double wTurnAngle = 0.1f;
    const float wAvailableAngle = 0.1f;
    const double wDist = 0.1f;
    }
    // wanglijie add 2024/5/8 for flat functional freekick
    namespace FREE_KICK_FLAT_PARAM
    {
    const double wTurnAngle = 0.25f;
    const double wCanFlat = 0.35f;
    const double wNextShoot = 0.20f;
    const double wDist = 0.4f;
    const double wBack = 0.05f;
    const double wTouchAngle = 0.1f;
    const double wClosestAllyDist = 0.20f;
    } // namespace FREE_KICK_FLAT_PARAM
    
    namespace LAUTARO_WAIT_PARAM
    {
    const double wClosestEnemyDist = 0.3f;
    const double wDistToLukaku = 0.1f;
    const double wFront = 0.12f;
    const double wShootAngle = 0.1f;
    const double wLukakuCanPass = 0.2f;
    const double wEnemyInCircle = 0.3f;
    const double wBallDist = 0.2f;
    const double wSide = 0.2f;
    } // namespace LAUTARO_WAIT_PARAM

    namespace COUNTER_PASS_PARAM {
    const float wClosestAllyDist = 0.3f;
    const float wFront = 0.0f;
    const float wClosestEnemyDist = 0.0f;
    const float wTurnAngle = 0.0f;
    }

    namespace SUPPRESSIVE_PASS_PARAM {
    const float wDist = 0.20f;
    const float wAvailableAngle = 0.25f;
    const float wTurnAngle = 0.10f;
    const float wClosestEnemyDist = 0.25f;
    const float wUnderPass = 0.0f;
    const float wPenaltyCorner = 0.05f;
    const float wArcTop = 0.05f;
    const float wClosestAllyDist = 0.0f;
    }

}
CPassPosEvaluate::CPassPosEvaluate(){
    ZSS::ZParamManager::instance()->loadParam(FREEKICK_RANGE, "FreeKick/range", 3000);
    ZSS::ZParamManager::instance()->loadParam(FREE_KICK_DEBUG, "FreeKick/DEBUG", false);
    ZSS::ZParamManager::instance()->loadParam(BREAKTHROUGH_INCLINATION, "Messi/BREAKTHROUGH_INCLINATION", 0.0);
//    ZSS::ZParamManager::instance()->loadParam(FREE_KICK_PARAM::wAngle2Goal, "FreeKick/Angle2Goal", 0.0);
    ZSS::ZParamManager::instance()->loadParam(FREE_KICK_PARAM::min2PenaltyDist, "FreeKick/ToPenaltyDist", 500);
    // ZSS::ZParamManager::instance()->loadParam(SkillChallenge2023, "Messi/SkillChallenge2023", false);
}

// zak modify to evaluateFunc with mode SELF_PASS
// float CPassPosEvaluate::evaluateSelfPass(CGeoPoint candidate, CGeoPoint neymarPos, float neymarDir, float rotVel, CGeoPoint finalPos)
// {
//     float basic_score = 100.0;
//     float alpha_score, beta_score;
//     float alpha_factor = -30, beta_factor = -150, deduction_factor = -100;
//     CVector me2nextVec = candidate-neymarPos;
//     CVector meVec = Utils::Polar2Vector(1, neymarDir);

//     //turn_angle part
//     float alpha = me2nextVec.theta(meVec);
//     alpha_score = alpha_factor*fabs(alpha);
//     //reversal turn deduction
//     if (alpha*rotVel<0) alpha_score += deduction_factor*fabs(alpha*rotVel);
//     //next step turn_angle part
//     CVector next2finalVec = finalPos-candidate;
//     float beta = next2finalVec.theta(me2nextVec);
//     beta_score = beta_factor*fabs(beta);

//     return alpha_score + beta_score + basic_score;
// }
std::vector<float> CPassPosEvaluate::evaluateFunc(CGeoPoint candidate,CGeoPoint leaderPos,EvaluateMode mode){
    std::vector<float> scores;
    CGeoPoint p0(candidate), p1(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), p2(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);

    // 計算有效射門角度
    float shootAngle = 0;
    // CShootRangeList shootRangeList(vision, 1, p0); zak debug: will heavily influence the result if player 1 isn't on the field!!!
    CShootRangeList shootRangeList(vision, p0); //added by zak, calculate the shoot range of the candidate point
    const CValueRangeList& shootRange = shootRangeList.getShootRange();
    if (shootRange.size() > 0) {
        auto bestRange = shootRange.getMaxRangeWidth();
        if(bestRange) {
            shootAngle = bestRange->getWidth();
        }
    }
    // 計算折射角,折射角越小越适合touch，touch角度要求小于60度
    CVector v1 = leaderPos - p0;
    CVector v2 = p1.midPoint(p2) - p0;
    float refracAngle = fabs(v1.dir() - v2.dir());
    refracAngle = refracAngle > PARAM::Math::PI ? 2*PARAM::Math::PI - refracAngle : refracAngle;
    // 計算離球門的距離
    float defDist = fabs(p0.dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)));
    float dist2Base = PARAM::Field::PITCH_LENGTH / 2 - p0.x();
    float Angle2Goal = fabs(fabs(Utils::Normalize(v2.dir())) - PARAM::Math::PI / 4);
    float Angle2Goal4FreeKick = (fabs(Utils::Normalize(v2.dir())) < PARAM::Math::PI / 4.0f && fabs(Utils::Normalize(v2.dir())) > PARAM::Math::PI / 9.0f) ? 1 : 0;
    // zak change to passAngle 2023/4/7
    // // 計算敵方到傳球線的距離
    // float passLineDist = 9999;
    // CGeoSegment BallLine(vision->ball().Pos(), p0);
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     if(!vision->theirPlayer(i ).Valid())
    //         continue;
    //     CGeoPoint targetPos = vision->theirPlayer(i ).Pos();
    //     float dist = std::min(BallLine.dist2Point(targetPos), 1000.0);
    //     if(dist < passLineDist)
    //         passLineDist = dist;
    // }
    // zak debug zak debug: lack consideration  2023/4/6
    // //zak debug: teammate on pass line
    // float passLineDist = 9999;
    // CGeoSegment BallLine(vision->ball().Pos(), p0);
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     if(!vision->theirPlayer(i).Valid())
    //         continue;
    //     CGeoPoint targetPos = vision->theirPlayer(i).Pos();
    //     float dist = std::min(BallLine.dist2Point(targetPos), 2000.0);
    //     if(dist < passLineDist)
    //         passLineDist = dist;
    // }
    // for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
    //     if(!vision->ourPlayer(i).Valid())
    //         continue;
    //     CGeoPoint targetPos = vision->ourPlayer(i).Pos();
    //     float dist = std::min(BallLine.dist2Point(targetPos), 2000.0);
    //     if(dist < passLineDist)
    //         passLineDist = dist;
    // }
    // available pass angle
    float availableAngle = 9999;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->theirPlayer(i).Valid())
            continue;
        // ignore if the player is farer than the potential pass pos
        if(vision->theirPlayer(i).Pos().dist(leaderPos) > p0.dist(leaderPos) + 300)
            continue;
        CVector leader2Them = vision->theirPlayer(i).Pos() - leaderPos;
        CVector leader2Pass = p0 - leaderPos;
        float passAngle = fabs(leader2Them.dir() - leader2Pass.dir());
        passAngle = passAngle > PARAM::Math::PI ? 2*PARAM::Math::PI - passAngle : passAngle;
        if(passAngle < availableAngle)
            availableAngle = passAngle;
    }
    // 计算接球转身传球需要的角度  zak note: 应该表达的是leader想要传球需要转过的角度，在leader未拿球时就开始计算更方便的接球点
    CGeoPoint ballPos = vision->ball().Pos();
    CVector leaderToBall = ballPos - leaderPos;
    CVector leaderToPassPos = p0 - leaderPos;
    CVector passPosToSelfPassDest = ZCUDAModule::instance()->getSelfPassFinalPos() - p0;
    float selfPassAngleDiff = leaderToPassPos.dir() - vision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).Dir();
    float turnAngle = fabs(leaderToBall.dir() - leaderToPassPos.dir());
    float turnAngle4SelfPass = fabs(selfPassAngleDiff);
    turnAngle = turnAngle > PARAM::Math::PI ? 2*PARAM::Math::PI - turnAngle : turnAngle;
    turnAngle4SelfPass = turnAngle4SelfPass > PARAM::Math::PI ? 2*PARAM::Math::PI - turnAngle4SelfPass : turnAngle4SelfPass;
    if(ballPos.x() < leaderPos.x()) turnAngle = PARAM::Math::PI;
    float reverseTurn = selfPassAngleDiff * vision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).RotVel() > 0 ?  
                        0 : fabs(vision->ourPlayer(MessiDecisionNew::Instance()->getLeaderNum()).RotVel());
    float nextTurnAngle = fabs(leaderToPassPos.dir() - passPosToSelfPassDest.dir());
    float passDist = leaderToPassPos.mod();
    // zak add: for supporter, calculate a score considering making next pass
    // note: idealy, should calculate scores according to the threat to pass to a better shooter
    // maybe use CUDA to do this, as it needs parallel calculation 2023/4/6
    float nextPassThreat = 0;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->ourPlayer(i).Valid())
            continue;
        if(i == MessiDecisionNew::Instance()->getLeaderNum()) continue;
        CVector candidateToTeammate = vision->ourPlayer(i).Pos() - p0;
        float angle = fabs(candidateToTeammate.dir() - leaderToPassPos.dir());
        angle = angle > PARAM::Math::PI ? 2*PARAM::Math::PI - angle : angle;
        float angleScore = angle > PARAM::Math::PI / 2 ? 0 : 1 - angle / PARAM::Math::PI / 2;
        float dist = vision->ourPlayer(i).Pos().dist(p0);
        float distScore = dist > 5000 ? 0 : 1 - dist / 5000;
        float dist2Goal = vision->ourPlayer(i).Pos().dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0));
        float dist2GoalScore = dist2Goal > 5000 ? 0 : 1 - dist2Goal / 5000;
        float score = 0.4 * angleScore + 0.2 * distScore + 0.4 * dist2GoalScore;
        if(score > nextPassThreat) {
            nextPassThreat = score;
        }
    }
    // 安全性 计算最近的敌方车的距离
    float closestEnemyDist = 9999;
    float closestEnemyDistToMe = 9999;
    for (int i=0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->theirPlayer(i).Valid())
            continue;
        if(Utils::InTheirPenaltyArea(vision->theirPlayer(i).Pos(), 0))
            continue;
        if(vision->theirPlayer(i).Pos().dist(p0) < closestEnemyDist)
            closestEnemyDist = vision->theirPlayer(i).Pos().dist(p0);
        if(vision->theirPlayer(i).Pos().dist(leaderPos) < closestEnemyDistToMe)
            closestEnemyDistToMe = vision->theirPlayer(i).Pos().dist(leaderPos);
    }
    float closestAllyDist = 9999;
    for (int i=0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->ourPlayer(i).Valid() || vision->ourPlayer(i).Pos().dist(leaderPos) < 500)
            continue;
        if(vision->ourPlayer(i).Pos().dist(p0) < closestAllyDist)
            closestAllyDist = vision->ourPlayer(i).Pos().dist(p0);
    }
    // 下底传中 zak modify to fit mullerrun and TIKI_TAKA; temp write for 2022 national game, NOT AN IDEAL SOLUTION
    bool sideOfPenalty = (p0.x() < PARAM::Field::PITCH_LENGTH/2 && p0.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500 &&
                          (p0.y() < -PARAM::Field::PENALTY_AREA_WIDTH / 2 || p0.y() > PARAM::Field::PENALTY_AREA_WIDTH / 2));
    bool inFrontOfPenalty = (p0.x() < PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH && p0.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 2500 &&
                            p0.y() > -PARAM::Field::PENALTY_AREA_WIDTH / 2 && p0.y() < PARAM::Field::PENALTY_AREA_WIDTH / 2);
//    float underPass =  sideOfPenalty || inFrontOfPenalty ? 1 : 0;
    float underPass = 0;
    if(sideOfPenalty)   underPass = 2.0 - (PARAM::Field::PITCH_LENGTH / 2 - p0.x()) / (PARAM::Field::PENALTY_AREA_DEPTH + 500);
    if(inFrontOfPenalty)  underPass = 0.2;
    //预测后卫
    float guardMinTime = 9999;
//    auto& ballp = vision->Ball().Pos();
    CGeoSegment shootLine1(p0, p1), shootLine2(p0, p2);
    CGeoPoint p = WorldModel::Instance()->penaltyIntersection(shootLine1),
              q = WorldModel::Instance()->penaltyIntersection(shootLine2);
    WorldModel::Instance()->normalizeCoordinate(p);
    WorldModel::Instance()->normalizeCoordinate(q);
//    GDebugEngine::Instance()->gui_debug_msg(p, "IP",COLOR_RED);
//    GDebugEngine::Instance()->gui_debug_msg(q,"IQ", COLOR_RED);
    for(int i = 1; i < PARAM::Field::MAX_PLAYER; i++) {
        const PlayerVisionT& enemy = vision->theirPlayer(i);
        if (!Utils::InTheirPenaltyArea(enemy.Pos(), 0) && Utils::InTheirPenaltyArea(enemy.Pos(), 50)) {
            float pTime = WorldModel::Instance()->preditTheirGuard(enemy, p);
            float qTime = WorldModel::Instance()->preditTheirGuard(enemy, q);
            if (pTime < guardMinTime) {
                guardMinTime = pTime;
            }
            if (qTime < guardMinTime) {
                guardMinTime = qTime;
            }
        }
    }
    //Jack adds, for threatening passing
    double inArcTop = 0;
    double inPenaltyCorner = 0;
    double inPenaltyThreat = 0;
    if((candidate.x() >= 2550 && candidate.x() <= 3075 && fabs(candidate.y()) <= 1333) || (candidate.x() >= 1875 && candidate.x() <= 2550 && fabs(candidate.y()) <= 666)) {
        inArcTop = 0.5;
    }
    if((candidate.x() >= 2925 && candidate.x() <= 3300) && ((candidate.y()>= 933 && candidate.y()<= 1466)||(candidate.y()<= -933 && candidate.y() >= -1466))) {
        inPenaltyCorner = 0.5;
    }
    if(Utils::InTheirPenaltyArea(candidate, 0) && !Utils::InTheirPenaltyArea(candidate, -400) && ballPos.x() > PARAM::Field::PITCH_LENGTH / 2 - PARAM::Field::PENALTY_AREA_DEPTH && (candidate.y() * ballPos.y() < 0)) {
        double dist2base = PARAM::Field::PITCH_LENGTH / 2 - candidate.x();
        if (dist2base > PARAM::Field::PENALTY_AREA_DEPTH / 2) {
            inPenaltyThreat = 0.6;
        } else {
            inPenaltyThreat = 0.6 * (dist2base / (PARAM::Field::PENALTY_AREA_DEPTH / 2)) * (dist2base / (PARAM::Field::PENALTY_AREA_DEPTH / 2));
        }
    } else if(Utils::InTheirPenaltyArea(candidate, 0) && fabs(candidate.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 - 200 && ballPos.x() < PARAM::Field::PITCH_LENGTH / 2 - PARAM::Field::PENALTY_AREA_DEPTH && ballPos.x() > PARAM::Field::PITCH_LENGTH / 4) {
        inPenaltyThreat = 0.4;
    } else if (Utils::InTheirPenaltyArea(candidate, 0)) {
        inPenaltyThreat = -10;
    }
    if(Utils::InTheirPenaltyArea(candidate, 0) && (candidate.y() * ballPos.y() > 0 ? fabs(candidate.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 4 : fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 - 400) && ballPos.x() < PARAM::Field::PITCH_LENGTH / 2 - PARAM::Field::PENALTY_AREA_DEPTH) {
        inPenaltyThreat = -10;
    }
    float sectorScore;
    float candiDir = RUNPOS_PARAM::maxSectorDir;
    float candiDist = RUNPOS_PARAM::maxSectorDist;
//    float candiDir = (candidate - ball.Pos()).dir();
//    float candiDist = candidate.dist(ball.Pos());
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(vision->theirPlayer(i).Valid()) {
            const PlayerVisionT& enemy = vision->theirPlayer(i);
            float baseDir = (enemy.Pos() - vision->ball().Pos()).dir();
            float baseDist = enemy.Pos().dist(vision->ball().Pos());
//            if (fabs(Utils::Normalize(candiDir - baseDir)) < RUNPOS_PARAM::maxSectorDir && candiDist > baseDist) {
//                candiDir = fabs(Utils::Normalize(candiDir - baseDir));
//                candiDist = (candiDist - baseDist) > RUNPOS_PARAM::maxSectorDist ? RUNPOS_PARAM::maxSectorDist : candiDist - baseDist;
//            }
            if (fabs(Utils::Normalize((candidate - vision->ball().Pos()).dir() - baseDir)) < RUNPOS_PARAM::maxSectorDir && candidate.dist(vision->ball().Pos()) > baseDist) {
                candiDir = std::min(fabs(Utils::Normalize((candidate - vision->ball().Pos()).dir() - baseDir)), double(candiDir));
                candiDist = std::min(candidate.dist(vision->ball().Pos()), double(candiDist));
            }
        }
    }

    // wanglijie add 2023/11/25
    //计算区域匹配的权重
    double AreaMatchWeight = 0.0;
    int leaderArea = divideArea(leaderPos);
    int p0Area = divideArea(p0);
    AreaMatchWeight = calculateAreaMatchWeight(p0Area);
    
    double targetAreaThreat = 0.0; 
    if (ZSkillUtils::instance()->isInWeakSideArea(leaderPos)) {
        targetAreaThreat = -1.0;
    }else if (ZSkillUtils::instance()->isInWeakSideArea(p0) && ZSkillUtils::instance()->getWeakSide() != WeakSideArea::NONESIDE) {
        targetAreaThreat = 1.0;
    }
    
    // 计算区域中敌人的数量
    int AreaEnemyNum = 0;
    
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->theirPlayer(i).Valid())
            continue;
        if(divideArea(vision->theirPlayer(i).Pos()) == leaderArea)
            AreaEnemyNum++;
    }
    double areaEnemyWeight;
    if(AreaEnemyNum == 0){
        areaEnemyWeight = 1.0;
    }
    if(AreaEnemyNum == 1){
        areaEnemyWeight = 0.8;
    }
    if(AreaEnemyNum >= 2){
        areaEnemyWeight = 1 / AreaEnemyNum;
    }

    //caculate BallOut
    //用p0所在区域的相邻区域的地方车数量与下一传威胁来表征出球系数表征
    float ballOutWeight = 0;
    int NearbyAreaEnemyNum = 0;
    double ballOutSecurity = 0.0;
    switch (p0Area)
    {
    case backSideWayArea:
        NearbyAreaEnemyNum = calculateAreaEnemyNum(middleMidWayArea) + calculateAreaEnemyNum(middleSideWayArea);
        break;
    case middleSideWayArea:
        NearbyAreaEnemyNum = calculateAreaEnemyNum(frontSideWayArea) + calculateAreaEnemyNum(middleMidWayArea);
        break;
    case frontSideWayArea:
        NearbyAreaEnemyNum = calculateAreaEnemyNum(middleSideWayArea) + calculateAreaEnemyNum(frontMidWayArea);
        break;
    case backMidWayArea:
        NearbyAreaEnemyNum = calculateAreaEnemyNum(middleSideWayArea) + calculateAreaEnemyNum(middleMidWayArea);
        break;
    case middleMidWayArea:
        NearbyAreaEnemyNum = calculateAreaEnemyNum(middleSideWayArea) + calculateAreaEnemyNum(frontMidWayArea);
        break;
    case frontMidWayArea:
        NearbyAreaEnemyNum = calculateAreaEnemyNum(middleSideWayArea) + calculateAreaEnemyNum(frontSideWayArea);
        break;
    }
    if(NearbyAreaEnemyNum <= 2){
        ballOutSecurity = 1.0;
    }
    if(NearbyAreaEnemyNum >= 6){
        ballOutSecurity = 0.0;
    }
    if(NearbyAreaEnemyNum > 2 && NearbyAreaEnemyNum < 6){
        ballOutSecurity = 1 / NearbyAreaEnemyNum;
    }

    float w1 = 0.7;
    float w2 = 0.3;
    ballOutWeight = w1 * ballOutSecurity + w2 * nextPassThreat;

    //wang lijie add, free kick flat
    double nextShoot = 1;
    double firstPassDist = 0;
    double canFlat = 0;
    double backCoe = 0;
    double touchAngle = 0;
    CGeoPoint nextPoint = candidate;
    CGeoLine passLine = CGeoLine(ballPos, candidate);
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(vision->theirPlayer(i).Pos().dist(passLine.projection(vision->theirPlayer(i).Pos())) < 100) {
            canFlat = -9999;
            break;
        }
        canFlat = 1;
    }
    double interTime = 0.0;
    //nextShoot = ShootModule::Instance()->canShootFrom(vision, candidate, interTime) ? 1 : 0;
    double shootDist = candidate.dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0));
    if(shootDist >= PARAM::Field::PITCH_LENGTH / 3) {
        nextShoot -= (shootDist - PARAM::Field::PITCH_LENGTH / 3) / (PARAM::Field::PITCH_LENGTH / 3);
    }
    firstPassDist = candidate.dist(vision->ball().Pos());
    if(firstPassDist <= PARAM::Field::PITCH_LENGTH / 6 || firstPassDist >= PARAM::Field::PITCH_LENGTH / 3) {
        firstPassDist = -9999;
    }
    firstPassDist = firstPassDist / 4000;
    backCoe = (ballPos.x() - candidate.x()) / 1500;

    double receiverInterTime = 9999;
    int receiverNum = -1;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(vision->ourPlayer(i).Valid()) {
            double interTime = 0.0;
            interTime = predictedTime(vision->ourPlayer(i).Pos(), vision->allPlayer(i).Vel(), candidate);
            if (interTime < receiverInterTime) {
                receiverInterTime = interTime;
                receiverNum = i;
            }
        }
    }

    double enemyInterTime = 9999999;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(vision->theirPlayer(i).Valid()) {
            double interTime = 0.0;
            interTime = predictedTime(vision->theirPlayer(i).Pos(), vision->allPlayer(i).Vel(), candidate);
            if (interTime < enemyInterTime) {
                enemyInterTime = interTime;
            }
        }
    }
    double enemyInterWeight = 0.0;
    if (false && mode == WEAK_SIDE_PASS) {
        QString msg = QString("e%1|r%2").arg(enemyInterTime,3,'f',2).arg(receiverInterTime,3,'f',2).toLatin1();
        // GDebugEngine::Instance()->gui_debug_msg(p0, QString("e%1|r%2").arg(enemyInterTime,3,'f',2).arg(receiverInterTime,3,'f',2).toLatin1(), COLOR_GREEN);
    
        // GDebugEngine::Instance()->gui_debug_msg(p0 + CVector(0, 200), QString("receiverInterTime: %1").arg(receiverInterTime).toLatin1(), COLOR_GREEN);
        if (enemyInterTime > 3) {
            enemyInterTime = 3;
        }
        double bufferTime = 0.5;
        // double receiverInterWeight = 0.0;
        
        if(enemyInterTime > receiverInterTime + bufferTime) {
            enemyInterWeight = 0.5;
        } else {
            enemyInterWeight = enemyInterTime / (receiverInterTime + bufferTime) - 0.5;
        }
        msg += QString("|ew%1").arg(enemyInterWeight,3,'f',2).toLatin1();
        GDebugEngine::Instance()->gui_debug_msg(p0, msg.toLatin1(), COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_msg(p0 + CVector(0, 150), QString("ew%1").arg(enemyInterWeight,3,'f',2).toLatin1(), COLOR_GREEN);
    }
    /* lhc commented 2025.2.21 not used
    CGeoPoint shootP1 = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 650);
    CGeoPoint shootP2 = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -650);
    if(ballPos.y() > 0) {
        // 计算 candidate 和 ballPos 的向量
        double dx1 = candidate.x() - ballPos.x() ;
        double dy1 = candidate.y() - ballPos.y();
        // 计算 candidate 和 shootP1 的向量
        double dx2 = shootP1.x() - candidate.x();
        double dy2 = shootP1.y() - candidate.y();
        // 计算两个向量的夹角
        touchAngle = acos((dx1 * dx2 + dy1 * dy2) / (sqrt(dx1 * dx1 + dy1 * dy1) * sqrt(dx2 * dx2 + dy2 * dy2)));
    }
    else{
        // 计算 candidate 和 ballPos 的向量
        double dx1 = candidate.x() - ballPos.x() ;
        double dy1 = candidate.y() - ballPos.y();
        double dx2 = shootP2.x() - candidate.x();
        double dy2 = shootP2.y() - candidate.y();

        // 计算 candidate 和 shootP2 的向量
       

        // 计算两个向量的夹角
        touchAngle = acos((dx1 * dx2 + dy1 * dy2) / (sqrt(dx1 * dx1 + dy1 * dy1) * sqrt(dx2 * dx2 + dy2 * dy2)));
    }
        //std::cout << "touchAngle: " << touchAngle << std::endl;

    if(touchAngle > PARAM::Math::PI / 3){
        touchAngle = -0.5;
    } 
    else{
        touchAngle = 1 - touchAngle / (PARAM::Math::PI / 3);
    }
    */
    //std::cout << "touchAngleFliter: " << touchAngle << std::endl;
    //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 3000), QString("touch夹角: %1").arg(touchAngle).toLatin1(), COLOR_GREEN);


    // const double wClosestEnemyDist = 0.2f;
    // const double wDistToLukaku = 0.2f;
    // const double wFront = 0.2f;
    // const double wShootAngle = 0.1f;
    // const double wLukakuCanPass = 0.3f;
    // const double wEnemyInCircle = 0.2f;
    double distToLukaku = 0;
    double frontThreaten = 0;
    double LukakuCanPass = 0;
    int EnemyInCircle = 0;
    double ballDist = 0;
    double sideDist = 0;
    CGeoPoint LukakuPos = CGeoPoint(3800, 1800);
    distToLukaku = candidate.dist(LukakuPos) / 2300;
    if(distToLukaku < 800){
        distToLukaku = -100;
    }
    frontThreaten = (candidate.x() - 2200) / 3000;
    CGeoLine LukakuPassLine = CGeoLine(LukakuPos, candidate);
    LukakuCanPass = 1;
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(vision->theirPlayer(i).Pos().dist(LukakuPassLine.projection(vision->theirPlayer(i).Pos())) < 100) {
            LukakuCanPass = 0;
            break;
        }
    }
    vector<int> enemyNum;
    WorldModel::Instance()->getEnemyAmountInArea(candidate, 500, enemyNum, 0);   
    if(enemyNum.size() == 0){
        EnemyInCircle = 1;
        enemyNum.clear();
    } 
    ballDist = candidate.dist(ballPos) / 3000;
    if(fabs(candidate.y()) >= 2000 && fabs(candidate.y())<= 3000){
        sideDist = 1;
    }

    //zak add: avoid dangerous pass in backfield
    float frontPassScore = candidate.x() - leaderPos.x();

    // 归一化
    shootAngle = shootAngle > 25 ? 1 : shootAngle/25;
    refracAngle = refracAngle < PARAM::Math::PI/6 ? PARAM::Math::PI/6 : refracAngle;
    refracAngle = defDist < PARAM::Field::PITCH_LENGTH/2 ? 1 - refracAngle/PARAM::Math::PI : 0;  // 折射角在一定范围内给固定奖励
    defDist = 1 - defDist/PARAM::Field::PITCH_LENGTH;
    Angle2Goal = 1 - Angle2Goal/PARAM::Math::PI;
    // passLineDist = passLineDist > 2000 ? 1 : passLineDist / 2000;
    availableAngle = availableAngle > PARAM::Math::PI / 3 ? 1 : availableAngle / PARAM::Math::PI * 3;
    // turnAngle = turnAngle < PARAM::Math::PI/12 ? PARAM::Math::PI/12 : turnAngle;
    turnAngle = turnAngle > PARAM::Math::PI/6 ? PARAM::Math::PI/6 : turnAngle;
    turnAngle = 1 - turnAngle/PARAM::Math::PI;
    turnAngle4SelfPass = turnAngle4SelfPass < PARAM::Math::PI/6 ? PARAM::Math::PI/6 : turnAngle4SelfPass;
    turnAngle4SelfPass = 1 - turnAngle4SelfPass/PARAM::Math::PI;
    nextTurnAngle = nextTurnAngle < PARAM::Math::PI/6 ? PARAM::Math::PI/6 : nextTurnAngle;
    nextTurnAngle = 1 - nextTurnAngle/PARAM::Math::PI;
    reverseTurn = reverseTurn > 5 ? 1 : reverseTurn / 5;
    reverseTurn = 1 - reverseTurn;
    closestEnemyDist = closestEnemyDist > 2000 ? 1 : (closestEnemyDist < 50 ? 0 : (closestEnemyDist - 50)/2000);
    closestAllyDist = closestAllyDist < 200 ? 1 : (closestAllyDist > 2000 ? 0 : (2000 - closestAllyDist)/(2000 - 200));
    guardMinTime = guardMinTime > 999 ? 0 : guardMinTime > 2.0 ? 1 : guardMinTime / 2.0;
    sectorScore = candiDir / RUNPOS_PARAM::maxSectorDir * 0.3f + candiDist / RUNPOS_PARAM::maxSectorDist * 0.7f;
    frontPassScore = frontPassScore > PARAM::Field::PITCH_LENGTH / 4 ? 1 : frontPassScore / PARAM::Field::PITCH_LENGTH * 4;
    passDist = passDist > PARAM::Field::PITCH_LENGTH / 3 ? 1 : passDist / PARAM::Field::PITCH_LENGTH;
    dist2Base = 1 - dist2Base / PARAM::Field::PITCH_LENGTH * 2;
    float dist2SideLine = fabs(candidate.y()) - PARAM::Field::PITCH_WIDTH  * 3.5 / 9;
    dist2SideLine = dist2SideLine < 0 ? 1.0 : 1 - dist2SideLine / (PARAM::Field::PITCH_WIDTH / 2 - PARAM::Field::PITCH_WIDTH * 3.5 / 9);

    // float selfPassScore = ((candidate - leaderPos).mod() < 900.0 && closestEnemyDistToMe < 700 && !Utils::InTheirPenaltyArea(candidate, 1500))? BREAKTHROUGH_INCLINATION: 0.0;
//    if((candidate - leaderPos).mod() < 1000.0) printf("selfpass:%f\n",selfPassScore);
    float totalWeight = 0;
    switch (mode) {
    case PASS:
        totalWeight = PASS_PARAM::wDist + /*PASS_PARAM::wPassLineDist*/PASS_PARAM::wAvailableAngle + PASS_PARAM::wTurnAngle
                 + PASS_PARAM::wClosestEnemyDist + PASS_PARAM::wUnderPass + PASS_PARAM::wPenaltyCorner + PASS_PARAM::wArcTop;
        scores.push_back(1/totalWeight * 100 * (PASS_PARAM::wDist * defDist
                        //  + PASS_PARAM::wPassLineDist * passLineDist
                        + PASS_PARAM::wAvailableAngle * availableAngle
                        + PASS_PARAM::wTurnAngle * turnAngle
                        + PASS_PARAM::wClosestEnemyDist * closestEnemyDist
                        + PASS_PARAM::wUnderPass * underPass
                        + PASS_PARAM::wPenaltyCorner * inPenaltyCorner
                        + PASS_PARAM::wArcTop * inArcTop));
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wDist * defDist);
        // scores.push_back(1/totalWeight * 100 * PASS_PARAM::wPassLineDist * passLineDist);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wAvailableAngle * availableAngle);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wUnderPass * underPass);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wPenaltyCorner * inPenaltyCorner);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wArcTop * inArcTop);
        break;
    case DIRECT_PASS:
        totalWeight = DIRECT_PASS_PARAM::wDist + /*DIRECT_PASS_PARAM::wPassLineDist*/DIRECT_PASS_PARAM::wAvailableAngle + DIRECT_PASS_PARAM::wTurnAngle
                 + DIRECT_PASS_PARAM::wClosestEnemyDist + DIRECT_PASS_PARAM::wUnderPass + DIRECT_PASS_PARAM::wPenaltyCorner + DIRECT_PASS_PARAM::wArcTop 
                 + DIRECT_PASS_PARAM::wClosestAllyDist;
        scores.push_back(1/totalWeight * 100 * (DIRECT_PASS_PARAM::wDist * defDist
                        //  + DIRECT_PASS_PARAM::wPassLineDist * passLineDist
                        + DIRECT_PASS_PARAM::wAvailableAngle * availableAngle
                        + DIRECT_PASS_PARAM::wTurnAngle * turnAngle
                        + DIRECT_PASS_PARAM::wClosestEnemyDist * closestEnemyDist
                        + DIRECT_PASS_PARAM::wUnderPass * underPass
                        + DIRECT_PASS_PARAM::wPenaltyCorner * inPenaltyCorner
                        + DIRECT_PASS_PARAM::wArcTop * inArcTop
                        + DIRECT_PASS_PARAM::wClosestAllyDist * closestAllyDist));
        scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wDist * defDist);
        // scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wPassLineDist * passLineDist);
        scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wAvailableAngle * availableAngle);
        scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wUnderPass * underPass);
        scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wPenaltyCorner * inPenaltyCorner);
        scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wArcTop * inArcTop);
        scores.push_back(1/totalWeight * 100 * DIRECT_PASS_PARAM::wClosestAllyDist * closestAllyDist);
        break;
    case PASS_CHIP:
        totalWeight = PASS_CHIP_PARAM::wDist + PASS_CHIP_PARAM::wClosestAllyDist /*+ PASS_CHIP_PARAM::wPassLineDist + PASS_CHIP_PARAM::wAvailableAngle*/ + PASS_CHIP_PARAM::wTurnAngle
                 + PASS_CHIP_PARAM::wClosestEnemyDist + PASS_CHIP_PARAM::wUnderPass + PASS_CHIP_PARAM::wPenaltyCorner + PASS_CHIP_PARAM::wPenaltyThreat;
        scores.push_back(1/totalWeight * 100 * (PASS_CHIP_PARAM::wDist * defDist
                        + PASS_CHIP_PARAM::wClosestAllyDist * closestAllyDist
                        //  + PASS_CHIP_PARAM::wPassLineDist * passLineDist
                        // + PASS_CHIP_PARAM::wAvailableAngle * availableAngle
                        + PASS_CHIP_PARAM::wTurnAngle * turnAngle
                        + PASS_CHIP_PARAM::wClosestEnemyDist * closestEnemyDist
                        + PASS_CHIP_PARAM::wUnderPass * underPass
                        + PASS_CHIP_PARAM::wPenaltyCorner * inPenaltyCorner
                        + PASS_CHIP_PARAM::wPenaltyThreat * inPenaltyThreat));
        scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wClosestAllyDist * closestAllyDist);
        // scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wPassLineDist * passLineDist);
        // scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wAvailableAngle * availableAngle);
        scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wUnderPass * underPass);
        scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wPenaltyCorner * inPenaltyCorner);
        scores.push_back(1/totalWeight * 100 * PASS_CHIP_PARAM::wPenaltyThreat * inPenaltyThreat);
        break;
    case WEAK_SIDE_PASS:
    // 
        totalWeight = WEAK_PASS_PARAM::wDist2Base + WEAK_PASS_PARAM::wTurnAngle + WEAK_PASS_PARAM::wClosestAllyDist /*+WEAK_PASS_PARAM::wEnemyInterTime */
                + WEAK_PASS_PARAM::wTargetAreaThreat + WEAK_PASS_PARAM::wDist2SideLine;
        scores.push_back(1/totalWeight * 100 * (WEAK_PASS_PARAM::wDist2Base * dist2Base
                        + WEAK_PASS_PARAM::wTurnAngle * turnAngle
                        + WEAK_PASS_PARAM::wDist2SideLine * dist2SideLine
                        + WEAK_PASS_PARAM::wClosestAllyDist * closestAllyDist
                        + WEAK_PASS_PARAM::wTargetAreaThreat * targetAreaThreat));
        scores.push_back(1/totalWeight * 100 * WEAK_PASS_PARAM::wDist2Base * dist2Base);
        scores.push_back(1/totalWeight * 100 * WEAK_PASS_PARAM::wTurnAngle * turnAngle); 
        scores.push_back(1/totalWeight * 100 * WEAK_PASS_PARAM::wDist2SideLine * dist2SideLine);
        scores.push_back(1/totalWeight * 100 * WEAK_PASS_PARAM::wClosestAllyDist * closestAllyDist);
        scores.push_back(1/totalWeight * 100 * WEAK_PASS_PARAM::wTargetAreaThreat * targetAreaThreat);
        // GDebugEngine::Instance()->gui_debug_x(p0, COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_msg(p0, QString("%1|%2|%3|%4|%5|%6").arg(1/totalWeight * 100 * WEAK_PASS_PARAM::wDist2Base * dist2Base,3,'f',2)
        //                                                                   .arg(1/totalWeight * 100 * WEAK_PASS_PARAM::wTurnAngle * turnAngle,3,'f',2)
        //                                                                   .arg(1/totalWeight * 100 * WEAK_PASS_PARAM::wDist2SideLine * dist2SideLine,3,'f',2)
        //                                                                   .arg(1/totalWeight * 100 * WEAK_PASS_PARAM::wTargetAreaThreat * targetAreaThreat,3,'f',2)
        //                                                                   .arg(ZSkillUtils::instance()->judgeSide(leaderPos))
        //                                                                   .arg(ZSkillUtils::instance()->getWeakSide())
        //                                                                   .toLatin1(), COLOR_GREEN);
        // GDebugEngine::Instance()->gui_debug_msg(leaderPos, QString("%1, %2|%3|%4").arg(leaderPos.x()).arg(leaderPos.y()).arg(ZSkillUtils::instance()->judgeSide(leaderPos)).arg(ZSkillUtils::instance()->getWeakSide()).toLatin1(), COLOR_GREEN);
        break;
    case SHOOT:
        totalWeight = SHOOT_PARAM::wShootAngle + SHOOT_PARAM::wRefracAngle
                + SHOOT_PARAM::wAngle2Goal + SHOOT_PARAM::wDist + /*SHOOT_PARAM::wPassLineDist*/SHOOT_PARAM::wAvailableAngle + SHOOT_PARAM::wGuardTime;
        scores.push_back(1/totalWeight * 100 * (SHOOT_PARAM::wShootAngle * shootAngle
                        + SHOOT_PARAM::wRefracAngle * refracAngle
                        + SHOOT_PARAM::wDist * defDist
                        + SHOOT_PARAM::wAngle2Goal * Angle2Goal
                        // + SHOOT_PARAM::wPassLineDist * passLineDist
                        + SHOOT_PARAM::wAvailableAngle * availableAngle
                        + SHOOT_PARAM::wGuardTime * guardMinTime
                        + SHOOT_PARAM::wClosestEnemyDist * closestEnemyDist
                        + SHOOT_PARAM::wFrontPass * frontPassScore));
                        // + SHOOT_PARAM::wPassDist * passDist));
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wShootAngle * shootAngle);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wRefracAngle * refracAngle);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wAngle2Goal * Angle2Goal);
        // scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wPassLineDist * passLineDist);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wAvailableAngle * availableAngle);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wGuardTime * guardMinTime);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wFrontPass * frontPassScore);
        break;
    case FREE_KICK:
        totalWeight = FREE_KICK_PARAM::wShootAngle + FREE_KICK_PARAM::wClosestEnemyDist + FREE_KICK_PARAM::wRefracAngle
                + FREE_KICK_PARAM::wAngle2Goal + FREE_KICK_PARAM::wDist + FREE_KICK_PARAM::wGuardTime + FREE_KICK_PARAM::wSector + /*FREE_KICK_PARAM::wPassLineDist*/FREE_KICK_PARAM::wAvailableAngle;
        scores.push_back(1/totalWeight * 100 * (FREE_KICK_PARAM::wShootAngle * shootAngle
                         + FREE_KICK_PARAM::wClosestEnemyDist * closestEnemyDist
                         + FREE_KICK_PARAM::wRefracAngle * refracAngle
                         + FREE_KICK_PARAM::wDist * defDist
                        //  + FREE_KICK_PARAM::wAngle2Goal * Angle2Goal4FreeKick
                         + FREE_KICK_PARAM::wAngle2Goal * Angle2Goal
                         + FREE_KICK_PARAM::wGuardTime * guardMinTime));
                        //  + FREE_KICK_PARAM::wSector * sectorScore
                        //  + FREE_KICK_PARAM::wPassLineDist * passLineDist
                        //  + FREE_KICK_PARAM::wAvailableAngle * availableAngle));
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wShootAngle * shootAngle);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wRefracAngle * refracAngle);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wDist * defDist);
        // scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wAngle2Goal * Angle2Goal4FreeKick);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wAngle2Goal * Angle2Goal);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wGuardTime * guardMinTime);
        // scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wSector * sectorScore);
        // scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wPassLineDist * passLineDist);
        // scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wAvailableAngle * availableAngle);
        break;
    //zak add: fit mullerrun
    // SUPPORT: transfer between leader and another player
    case SUPPORT:
        totalWeight = /*SUPPORT_PARAM::wPassLineDist*/SUPPORT_PARAM::wAvailableAngle + SUPPORT_PARAM::wTurnAngle + SUPPORT_PARAM::wClosestEnemyDist
                + SUPPORT_PARAM::wNextPassThreat;
        scores.push_back(1/totalWeight * 100 * (
                        // SUPPORT_PARAM::wPassLineDist * passLineDist
                        SUPPORT_PARAM::wAvailableAngle * availableAngle
                        + SUPPORT_PARAM::wTurnAngle * turnAngle
                        + SUPPORT_PARAM::wClosestEnemyDist * closestEnemyDist
                        + SUPPORT_PARAM::wNextPassThreat * nextPassThreat));
        // scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wPassLineDist * passLineDist);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wAvailableAngle * availableAngle);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wNextPassThreat * nextPassThreat);
        break;
    // BACK: pass in back field
    case BACK:
        totalWeight = SUPPORT_PARAM::wClosestEnemyDist + SUPPORT_PARAM::wTurnAngle + /*SUPPORT_PARAM::wPassLineDist*/SUPPORT_PARAM::wAvailableAngle
                + SUPPORT_PARAM::wFrontPass;
        scores.push_back(1/totalWeight * 100 * (
                        SUPPORT_PARAM::wClosestEnemyDist * closestEnemyDist
                        + SUPPORT_PARAM::wTurnAngle * turnAngle
                        // + SUPPORT_PARAM::wPassLineDist * passLineDist
                        + SUPPORT_PARAM::wAvailableAngle * availableAngle
                        + SUPPORT_PARAM::wFrontPass * frontPassScore));
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wTurnAngle * turnAngle);
        // scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wPassLineDist * passLineDist);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wAvailableAngle * availableAngle);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wFrontPass * frontPassScore);
        break;
    // zak add: for chip pass, no need to consider passLineDist, but considering space more
    case SUPPORT_CHIP:
        totalWeight = SUPPORT_PARAM::wTurnAngle + SUPPORT_PARAM::wClosestEnemyDist * 1.2 + SUPPORT_PARAM::wNextPassThreat;
        scores.push_back(1/totalWeight * 100 * (
                        + SUPPORT_PARAM::wTurnAngle * turnAngle
                        + SUPPORT_PARAM::wClosestEnemyDist * 1.2 * closestEnemyDist
                        + SUPPORT_PARAM::wNextPassThreat * nextPassThreat));
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wClosestEnemyDist * 1.2 * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wNextPassThreat * nextPassThreat);
        break;
    case BACK_CHIP:
        totalWeight = SUPPORT_PARAM::wClosestEnemyDist * 1.2 + SUPPORT_PARAM::wTurnAngle + SUPPORT_PARAM::wFrontPass;
        scores.push_back(1/totalWeight * 100 * (
                        SUPPORT_PARAM::wClosestEnemyDist * 1.2 * closestEnemyDist
                        + SUPPORT_PARAM::wTurnAngle * turnAngle
                        + SUPPORT_PARAM::wFrontPass * frontPassScore));
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wClosestEnemyDist * 1.2 * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * SUPPORT_PARAM::wFrontPass * frontPassScore);
        break;
    case SHOOT_CHIP:
        totalWeight = SHOOT_PARAM::wShootAngle + SHOOT_PARAM::wRefracAngle + SHOOT_PARAM::wAngle2Goal
                        + SHOOT_PARAM::wDist + SHOOT_PARAM::wGuardTime + SHOOT_PARAM::wClosestEnemyDist * 1.2;
        scores.push_back(1/totalWeight * 100 * (
                        SHOOT_PARAM::wShootAngle * shootAngle
                        + SHOOT_PARAM::wRefracAngle * refracAngle
                        + SHOOT_PARAM::wAngle2Goal * Angle2Goal
                        + SHOOT_PARAM::wDist * defDist
                        + SHOOT_PARAM::wGuardTime * guardMinTime
                        + SHOOT_PARAM::wClosestEnemyDist * 1.2 * closestEnemyDist
                        + SHOOT_PARAM::wFrontPass * frontPassScore));
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wShootAngle * shootAngle);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wRefracAngle * refracAngle);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wAngle2Goal * Angle2Goal);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wGuardTime * guardMinTime);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wClosestEnemyDist * 1.2 * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wFrontPass * frontPassScore);
        break;
    case SELF_PASS:
        totalWeight = SELF_PASS_PARAM::wShootAngle + SELF_PASS_PARAM::wDist + SELF_PASS_PARAM::wGuardTime + SELF_PASS_PARAM::wNextTurnAngle
                        + SELF_PASS_PARAM::wReverseTurn + SELF_PASS_PARAM::wClosestEnemyDist + SELF_PASS_PARAM::wTurnAngle4SelfPass;
        scores.push_back(1/totalWeight * 100 * (
                        SELF_PASS_PARAM::wShootAngle * shootAngle
                        + SELF_PASS_PARAM::wDist * defDist
                        + SELF_PASS_PARAM::wGuardTime * guardMinTime
                        + SELF_PASS_PARAM::wNextTurnAngle * nextTurnAngle
                        + SELF_PASS_PARAM::wReverseTurn * reverseTurn
                        + SELF_PASS_PARAM::wClosestEnemyDist * closestEnemyDist
                        + SELF_PASS_PARAM::wTurnAngle4SelfPass * turnAngle4SelfPass));
        scores.push_back(1/totalWeight * 100 * SELF_PASS_PARAM::wShootAngle * shootAngle);
        scores.push_back(1/totalWeight * 100 * SELF_PASS_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * SELF_PASS_PARAM::wGuardTime * guardMinTime);
        scores.push_back(1/totalWeight * 100 * SELF_PASS_PARAM::wNextTurnAngle * nextTurnAngle);
        scores.push_back(1/totalWeight * 100 * SELF_PASS_PARAM::wReverseTurn * reverseTurn);
        scores.push_back(1/totalWeight * 100 * SELF_PASS_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * SELF_PASS_PARAM::wTurnAngle4SelfPass * turnAngle4SelfPass);
        break;
    //wanglijie add 2023/10/4
    case TRANSITION:
        totalWeight = TRANSITION_PARAM::wAreaMatch + TRANSITION_PARAM::wEnemyNumber + TRANSITION_PARAM::wBallOut + TRANSITION_PARAM::wTurnAngle + TRANSITION_PARAM::wAvailableAngle;
        scores.push_back(1/totalWeight * 100 * (TRANSITION_PARAM::wAreaMatch * AreaMatchWeight + TRANSITION_PARAM::wEnemyNumber * areaEnemyWeight + TRANSITION_PARAM::wBallOut * ballOutWeight + TRANSITION_PARAM::wTurnAngle * turnAngle + TRANSITION_PARAM::wAvailableAngle * availableAngle));
        scores.push_back(1/totalWeight * 100 * TRANSITION_PARAM::wEnemyNumber * areaEnemyWeight);
        scores.push_back(1/totalWeight * 100 * TRANSITION_PARAM::wBallOut * ballOutWeight);
        scores.push_back(1/totalWeight * 100 * TRANSITION_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * TRANSITION_PARAM::wAvailableAngle * availableAngle);
        break;

    //wanglijie add 2024/5/11
   case FREE_KICK_FLAT:
        totalWeight = FREE_KICK_FLAT_PARAM::wNextShoot + FREE_KICK_FLAT_PARAM::wTurnAngle + FREE_KICK_FLAT_PARAM::wDist + FREE_KICK_FLAT_PARAM::wCanFlat ;//+ FREE_KICK_FLAT_PARAM::wBack;
        scores.push_back(1/totalWeight * 100 * (FREE_KICK_FLAT_PARAM::wNextShoot * nextShoot 
                                                    + FREE_KICK_FLAT_PARAM::wDist * firstPassDist
                                                    + FREE_KICK_FLAT_PARAM::wCanFlat * canFlat 
                                                    // + FREE_KICK_FLAT_PARAM::wBack * backCoe
                                                    + FREE_KICK_FLAT_PARAM::wTurnAngle * turnAngle));
        scores.push_back(1/totalWeight * 100 * FREE_KICK_FLAT_PARAM::wNextShoot * nextShoot);
           scores.push_back(1/totalWeight * 100 * FREE_KICK_FLAT_PARAM::wDist * firstPassDist);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_FLAT_PARAM::wCanFlat * canFlat);
        // scores.push_back(1/totalWeight * 100 * FREE_KICK_FLAT_PARAM::wBack * backCoe);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_FLAT_PARAM::wTurnAngle * turnAngle);
        // if(scores.front() > 0)
        //     GDebugEngine::Instance()->gui_debug_msg(p0, QString("%1|").arg(1/totalWeight * 100 * (FREE_KICK_FLAT_PARAM::wNextShoot * nextShoot
        //                                                             + FREE_KICK_FLAT_PARAM::wCanFlat * canFlat 
        //                                                             // + FREE_KICK_FLAT_PARAM::wBack * backCoe
        //                                                             + FREE_KICK_FLAT_PARAM::wTurnAngle * turnAngle),3,'f',2)
        //                                                               .toLatin1(), COLOR_GREEN);
        break;
   case LAUTARO_WAIT:
        totalWeight = LAUTARO_WAIT_PARAM::wClosestEnemyDist + LAUTARO_WAIT_PARAM::wDistToLukaku + LAUTARO_WAIT_PARAM::wFront + LAUTARO_WAIT_PARAM::wShootAngle + LAUTARO_WAIT_PARAM::wLukakuCanPass + LAUTARO_WAIT_PARAM::wEnemyInCircle;
        scores.push_back(1/totalWeight * 100 * (LAUTARO_WAIT_PARAM::wClosestEnemyDist * closestEnemyDist + LAUTARO_WAIT_PARAM::wDistToLukaku * distToLukaku + 
            LAUTARO_WAIT_PARAM::wFront * frontThreaten + LAUTARO_WAIT_PARAM::wShootAngle * shootAngle +
                LAUTARO_WAIT_PARAM::wLukakuCanPass * LukakuCanPass + LAUTARO_WAIT_PARAM::wEnemyInCircle * EnemyInCircle + 
                LAUTARO_WAIT_PARAM::wBallDist * ballDist + LAUTARO_WAIT_PARAM::wSide * sideDist));
        scores.push_back(1/totalWeight * 100 * LAUTARO_WAIT_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * LAUTARO_WAIT_PARAM::wDistToLukaku * distToLukaku);
        scores.push_back(1/totalWeight * 100 * LAUTARO_WAIT_PARAM::wFront * frontThreaten);
        scores.push_back(1/totalWeight * 100 * LAUTARO_WAIT_PARAM::wShootAngle * shootAngle);
        scores.push_back(1/totalWeight * 100 * LAUTARO_WAIT_PARAM::wLukakuCanPass * LukakuCanPass);
        scores.push_back(1/totalWeight * 100 * LAUTARO_WAIT_PARAM::wEnemyInCircle * EnemyInCircle);
        scores.push_back(1/totalWeight * 100 * LAUTARO_WAIT_PARAM::wBallDist * ballDist);
        scores.push_back(1/totalWeight * 100 * LAUTARO_WAIT_PARAM::wSide * sideDist);
        break;

    case COUNTER_PASS:
        totalWeight = COUNTER_PASS_PARAM::wClosestAllyDist
                        + COUNTER_PASS_PARAM::wFront
                        + COUNTER_PASS_PARAM::wClosestEnemyDist
                        + COUNTER_PASS_PARAM::wTurnAngle;

        scores.push_back(1 / totalWeight * 100 * (
                COUNTER_PASS_PARAM::wClosestAllyDist * closestAllyDist
                + COUNTER_PASS_PARAM::wFront * frontPassScore
                + COUNTER_PASS_PARAM::wClosestEnemyDist * closestEnemyDist
                + COUNTER_PASS_PARAM::wTurnAngle * turnAngle
            ));

        scores.push_back(1 / totalWeight * 100 * COUNTER_PASS_PARAM::wClosestAllyDist * closestAllyDist);
        scores.push_back(1 / totalWeight * 100 * COUNTER_PASS_PARAM::wFront * frontPassScore);
        scores.push_back(1 / totalWeight * 100 * COUNTER_PASS_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1 / totalWeight * 100 * COUNTER_PASS_PARAM::wTurnAngle * turnAngle);
        break;

    case SUPPRESSIVE_PASS:
        totalWeight = SUPPRESSIVE_PASS_PARAM::wDist + /*PASS_PARAM::wPassLineDist*/SUPPRESSIVE_PASS_PARAM::wAvailableAngle + SUPPRESSIVE_PASS_PARAM::wTurnAngle
                + SUPPRESSIVE_PASS_PARAM::wClosestEnemyDist + SUPPRESSIVE_PASS_PARAM::wUnderPass + SUPPRESSIVE_PASS_PARAM::wPenaltyCorner + SUPPRESSIVE_PASS_PARAM::wArcTop + SUPPRESSIVE_PASS_PARAM::wClosestAllyDist;
        scores.push_back(1/totalWeight * 100 * (SUPPRESSIVE_PASS_PARAM::wDist * defDist
                        + SUPPRESSIVE_PASS_PARAM::wAvailableAngle * availableAngle
                        + SUPPRESSIVE_PASS_PARAM::wTurnAngle * turnAngle
                        + SUPPRESSIVE_PASS_PARAM::wClosestEnemyDist * closestEnemyDist
                        + SUPPRESSIVE_PASS_PARAM::wUnderPass * underPass
                        + SUPPRESSIVE_PASS_PARAM::wPenaltyCorner * inPenaltyCorner
                        + SUPPRESSIVE_PASS_PARAM::wArcTop * inArcTop
                        + SUPPRESSIVE_PASS_PARAM::wClosestAllyDist * closestAllyDist));
        scores.push_back(1/totalWeight * 100 * SUPPRESSIVE_PASS_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * SUPPRESSIVE_PASS_PARAM::wAvailableAngle * availableAngle);
        scores.push_back(1/totalWeight * 100 * SUPPRESSIVE_PASS_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * SUPPRESSIVE_PASS_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * SUPPRESSIVE_PASS_PARAM::wUnderPass * underPass);
        scores.push_back(1/totalWeight * 100 * SUPPRESSIVE_PASS_PARAM::wPenaltyCorner * inPenaltyCorner);
        scores.push_back(1/totalWeight * 100 * SUPPRESSIVE_PASS_PARAM::wArcTop * inArcTop);
        scores.push_back(1/totalWeight * 100 * SUPPRESSIVE_PASS_PARAM::wClosestAllyDist * closestAllyDist);
        break;
    }
    return scores;
}

std::vector<CGeoPoint> CPassPosEvaluate::generateFreeKickPoints_static(){
    // 跟球门的距离
    static const int MIN_DIST_TO_GOAL = 1100;
    static const int MAX_DIST_TO_GOAL = MIN_DIST_TO_GOAL + FREEKICK_RANGE;
    // 跟球门的夹角
    static const int MAX_ANGLE_TO_GOAL = 60;
    // 距离、角度的最小单位
    static const int DIST_UNIT = 100;
    static const int ANGLE_UNIT = 3;
    // 挑球距离
    static const int MAX_CHIP_DIST = 6000;
    // 根据不同开球位置设置不同的起始点
    CGeoPoint GOAL;
    CGeoPoint kickStartPos;
    bool reference_line = false;
    if (VisionModule::Instance()->getCurrentRefereeMsg() == "OurBallPlacement") {
        kickStartPos.fill(RefereeBoxInterface::Instance()->getBallPlacementPosX(), RefereeBoxInterface::Instance()->getBallPlacementPosY());
    } else {
        kickStartPos = vision->ball().Pos();
    }
    GOAL.fill((PARAM::Field::PITCH_LENGTH / 2 - kickStartPos.x()) < MAX_CHIP_DIST ? PARAM::Field::PITCH_LENGTH / 2 : kickStartPos.x() + MAX_CHIP_DIST, 0);
    double freekickPointBuf = 0;
    freekickPointBuf = (PARAM::Field::PITCH_WIDTH / 2 - std::fabs(kickStartPos.y())) / 3;
    // 生成候选点
    std::vector<CGeoPoint> candidates;
    if(kickStartPos.x()<0){
        for (int dist=MIN_DIST_TO_GOAL; dist<=MAX_DIST_TO_GOAL; dist+=DIST_UNIT) {
            for (int angle=-MAX_ANGLE_TO_GOAL; angle<=MAX_ANGLE_TO_GOAL; angle+=ANGLE_UNIT) {
                CGeoPoint candidate = GOAL + Utils::Polar2Vector(dist, (angle + 180)*PARAM::Math::PI/180);
                candidate = candidate + Utils::Polar2Vector(freekickPointBuf, PARAM::Math::PI / 2 * ((candidate.y() > 0) ? 1 : -1));
                if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist/10))
                    continue;
                if (candidate.dist(kickStartPos) < PARAM::Field::PITCH_LENGTH / 6) //防止离球过近
                    continue;
                if (candidate.dist(kickStartPos) > MAX_CHIP_DIST)
                    continue;
                if(!Utils::IsInField(candidate, 50)) continue;
                //if (std::fabs(kickStartPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                    //continue;
                //if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                    //continue;
//                GDebugEngine::Instance()->gui_debug_x(candidate);
                candidates.push_back(candidate);
            }
        }
    }
    else if(kickStartPos.x()>=0){
        if(kickStartPos.y()<PARAM::Field::PITCH_WIDTH/6 && kickStartPos.y()>-PARAM::Field::PITCH_WIDTH/6){
            for(double c_x=kickStartPos.x();c_x < PARAM::Field::PITCH_LENGTH/2 -PARAM::Field::PENALTY_AREA_DEPTH; c_x+=DIST_UNIT){
                for(double c_y=-PARAM::Field::PITCH_WIDTH/6-1500;c_y<PARAM::Field::PITCH_WIDTH/6+1500;c_y+=DIST_UNIT){
                    CGeoPoint candidate(c_x,c_y);
                    if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist))
                        continue;
                    if (candidate.dist(kickStartPos) < PARAM::Field::PITCH_LENGTH / 6) //防止离球过近
                        continue;
                    if (candidate.dist(kickStartPos) > MAX_CHIP_DIST)
                        continue;
                    if(!Utils::IsInField(candidate, 800)) continue;
                    //if (std::fabs(kickStartPos.y()) > PARAM::Fi‘eld::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                        //continue;
                    //if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                        //continue;
//                    GDebugEngine::Instance()->gui_debug_x(candidate);
                    candidates.push_back(candidate);
                }
            }
        }
        else if(kickStartPos.x()<3500){
            CGeoPoint referencepoint = CGeoPoint(PARAM::Field::PITCH_LENGTH/2-kickStartPos.x()*0.5,0);
            if(reference_line)GDebugEngine::Instance()->gui_debug_line(kickStartPos,referencepoint);
            double start_ang = (referencepoint-kickStartPos).dir()*180/PARAM::Math::PI;
            double ang_variance = 55;
            for (int dist=1000; dist<=MAX_DIST_TO_GOAL*2; dist+=2*DIST_UNIT) {
                for (int angle=start_ang-ang_variance; angle<=start_ang+ang_variance; angle+=ANGLE_UNIT) {
                    CGeoPoint candidate = kickStartPos + Utils::Polar2Vector(dist, (angle)*PARAM::Math::PI/180);
                    //candidate = candidate + Utils::Polar2Vector(freekickPointBuf, PARAM::Math::PI / 2 * ((candidate.y() > 0) ? 1 : -1));
                    if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist))
                        continue;
                    if(!Utils::IsInField(candidate, 800)) continue;
                    if (candidate.dist(kickStartPos) > MAX_CHIP_DIST)
                        continue;
//                    if (candidate.dist(vision->ball().Pos()) < PARAM::Field::PITCH_LENGTH / 6) //防止离球过近
//                        continue;
                    //if (std::fabs(kickStartPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                        //continue;
                    //if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                        //continue;
//                    GDebugEngine::Instance()->gui_debug_x(candidate);
                    candidates.push_back(candidate);
                }
            }
        }
        else{
            if(reference_line)GDebugEngine::Instance()->gui_debug_line(kickStartPos,CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2*PARAM::Field::PENALTY_AREA_DEPTH,0));
            double start_ang = (CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2*PARAM::Field::PENALTY_AREA_DEPTH,0)-kickStartPos).dir()*180/PARAM::Math::PI;
            double ang_variance = 55;
            for (int dist=1000; dist<=MAX_DIST_TO_GOAL*2; dist+=2*DIST_UNIT) {
                for (int angle=start_ang-ang_variance; angle<=start_ang+ang_variance; angle+=ANGLE_UNIT) {
                    CGeoPoint candidate = kickStartPos + Utils::Polar2Vector(dist, (angle)*PARAM::Math::PI/180);
                    //candidate = candidate + Utils::Polar2Vector(freekickPointBuf, PARAM::Math::PI / 2 * ((candidate.y() > 0) ? 1 : -1));
                    if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist))
                        continue;
                    if(!Utils::IsInField(candidate, 800)) continue;
                    if(candidate.dist(GOAL) > 4000) continue;
                    if (candidate.dist(kickStartPos) > MAX_CHIP_DIST)
                        continue;
//                    if (candidate.dist(vision->ball().Pos()) < PARAM::Field::PITCH_LENGTH / 6) //防止离球过近
//                        continue;
                    //if (std::fabs(kickStartPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                        //continue;
                    //if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                        //continue;
//                    GDebugEngine::Instance()->gui_debug_x(candidate);
                    candidates.push_back(candidate);
                }
            }

        }
    }
    if(FREE_KICK_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("BUFDIST: %1").arg(freekickPointBuf).toLatin1(), COLOR_ORANGE);
    // for(int i = 0; i< candidates.size(); i++){
    //     GDebugEngine::Instance()->gui_debug_x(candidates[i],COLOR_ORANGE);
    // }
    return candidates;
}
std::vector<CGeoPoint> CPassPosEvaluate::generateFreeKickPoints(){
    // 跟球门的距离
    static const int MIN_DIST_TO_GOAL = 1100;
    static const int MAX_DIST_TO_GOAL = MIN_DIST_TO_GOAL + FREEKICK_RANGE;
    // 跟球门的夹角
    static const int MAX_ANGLE_TO_GOAL = 60;
    // 距离、角度的最小单位
    static const int DIST_UNIT = 100;
    static const int ANGLE_UNIT = 3;
    // 挑球距离
    static const int MAX_CHIP_DIST = 6000;
    // 根据不同开球位置设置不同的起始点
    CGeoPoint GOAL;
    double freekickPointBuf = 0;
    CGeoPoint kickStartPos;
    if (VisionModule::Instance()->getCurrentRefereeMsg() == "OurBallPlacement") {
        kickStartPos.fill(RefereeBoxInterface::Instance()->getBallPlacementPosX(), RefereeBoxInterface::Instance()->getBallPlacementPosY());
    } else {
        kickStartPos = vision->ball().Pos();
    }
    GOAL.fill((PARAM::Field::PITCH_LENGTH / 2 - kickStartPos.x()) < MAX_CHIP_DIST ? PARAM::Field::PITCH_LENGTH / 2 : kickStartPos.x() + MAX_CHIP_DIST, 0);
    freekickPointBuf = (PARAM::Field::PITCH_WIDTH / 2 - std::fabs(kickStartPos.y())) / 3;
    // 生成候选点
    std::vector<CGeoPoint> candidates;
    for (int dist=MIN_DIST_TO_GOAL; dist<=MAX_DIST_TO_GOAL; dist+=DIST_UNIT) {
        for (int angle=-MAX_ANGLE_TO_GOAL; angle<=MAX_ANGLE_TO_GOAL; angle+=ANGLE_UNIT) {
            CGeoPoint candidate = GOAL + Utils::Polar2Vector(dist, (angle + 180)*PARAM::Math::PI/180);
            candidate = candidate + Utils::Polar2Vector(freekickPointBuf, PARAM::Math::PI / 2 * ((candidate.y() > 0) ? 1 : -1));
            if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist))
                continue;
            if (candidate.dist(vision->ball().Pos()) < PARAM::Field::PITCH_LENGTH / 4) //防止离球过近
                continue;
            if (std::fabs(kickStartPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                continue;
            if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                continue;
            candidates.push_back(candidate);
        }
    }
    if(FREE_KICK_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("BUFDIST: %1").arg(freekickPointBuf).toLatin1(), COLOR_ORANGE);
    return candidates;
}

bool CPassPosEvaluate::passBack(CGeoPoint candidate,CGeoPoint leaderPos, bool isFlat){
    // return ((leaderPos.x() < PARAM::Field::PITCH_LENGTH/6 && candidate.x() < leaderPos.x())
    //         || (leaderPos.x() >= PARAM::Field::PITCH_LENGTH/6 && candidate.x() < PARAM::Field::PITCH_LENGTH/6));
    //zak change: allow pass back in the middle of the field 2023/4/6
    if(isFlat)
        return (leaderPos.x() < PARAM::Field::PITCH_LENGTH / 6 && candidate.x() < leaderPos.x())
            || (leaderPos.x() > PARAM::Field::PITCH_LENGTH / 6 && candidate.x() < leaderPos.x() - 1300);
    else
        return ((leaderPos.x() < PARAM::Field::PITCH_LENGTH / 3 && candidate.x() < leaderPos.x())
            || (leaderPos.x() > PARAM::Field::PITCH_LENGTH / 3 && candidate.x() < PARAM::Field::PITCH_LENGTH / 4));
}

bool CPassPosEvaluate::pass2lowThreat(CGeoPoint candidate,CGeoPoint leaderPos){
    return (leaderPos.x() > PARAM::Field::PITCH_LENGTH/4 && fabs(candidate.y()) > PARAM::Field::PITCH_WIDTH/3);
}

bool CPassPosEvaluate::passTooClose(CGeoPoint candidate, CGeoPoint leaderPos, bool selfPass){
    return (leaderPos.dist(candidate) < minPassDist && !selfPass) || leaderPos.dist(candidate) < minSelfPassDist;
}
bool CPassPosEvaluate::chipInvalid(CGeoPoint candidate, CGeoPoint leaderPos){
     return leaderPos.dist(candidate) < minchipPassDist || leaderPos.dist(candidate) > maxchipPassDist;
}
bool CPassPosEvaluate::passAcrossPenalty(CGeoPoint candidate, CGeoPoint leaderPos){
    double threshold = 500;
    CGeoLine leader2Candi(leaderPos, candidate);
    //judge pos across our penalty
    CGeoPoint ourLeftTop(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2+threshold);
    CGeoPoint ourRightDown(-PARAM::Field::PITCH_LENGTH/2+PARAM::Field::PENALTY_AREA_DEPTH+threshold, -PARAM::Field::PENALTY_AREA_WIDTH/2-threshold);
    CGeoRectangle ourPenaltyRectangle(ourLeftTop, ourRightDown);
    CGeoLineRectangleIntersection melineOurPenaltyIntersection(leader2Candi, ourPenaltyRectangle);
    bool InOurPenalty = (melineOurPenaltyIntersection.point1()-candidate)*(melineOurPenaltyIntersection.point2()-candidate) < 0;
    bool AcrossOurPenalty = (leaderPos-melineOurPenaltyIntersection.point1())*(candidate-melineOurPenaltyIntersection.point1()) < 0 && (leaderPos-melineOurPenaltyIntersection.point2())*(candidate-melineOurPenaltyIntersection.point2()) < 0;
    if (melineOurPenaltyIntersection.intersectant() && (InOurPenalty || AcrossOurPenalty)) return true;
    //judge pos across their penalty
    CGeoPoint theirLeftTop(PARAM::Field::PITCH_LENGTH/2-PARAM::Field::PENALTY_AREA_DEPTH-threshold, PARAM::Field::PENALTY_AREA_WIDTH/2+threshold);
    CGeoPoint theirRightDown(PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PENALTY_AREA_WIDTH/2-threshold);
    CGeoRectangle theirPenaltyRectangle(theirLeftTop, theirRightDown);
    CGeoLineRectangleIntersection melineTheirPenaltyIntersection(leader2Candi, theirPenaltyRectangle);
    bool InTheirPenalty = (melineTheirPenaltyIntersection.point1()-candidate)*(melineTheirPenaltyIntersection.point2()-candidate) < 0;
    bool AcrossTheirPenalty = (leaderPos-melineTheirPenaltyIntersection.point1())*(candidate-melineTheirPenaltyIntersection.point1()) < 0 && (leaderPos-melineTheirPenaltyIntersection.point2())*(candidate-melineTheirPenaltyIntersection.point2()) < 0;
    if (melineTheirPenaltyIntersection.intersectant() && (InTheirPenalty || AcrossTheirPenalty)) return true;
    return false;
}
bool CPassPosEvaluate::canTouch(const CGeoPoint &candidate, const CGeoPoint &leaderPos, const CGeoPoint &ballPos){
    CVector leader2Ball = ballPos - leaderPos;
    CVector leader2Candidate = candidate - leaderPos;
    return fabs(Utils::Normalize(leader2Ball.dir() - leader2Candidate.dir())) < PARAM::Math::PI / 4;
}
bool CPassPosEvaluate::passBlocked(const CGeoPoint &candidate, const CGeoPoint &leaderPos){
    CGeoSegment leader2Candidate(leaderPos, candidate);
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(vision->theirPlayer(i).Valid()){
            if(leader2Candidate.dist2Point(vision->theirPlayer(i).Pos()) < 1.5 * PARAM::Vehicle::V2::PLAYER_SIZE){
                return true;
            }
        }
    }
    return false;
}
bool CPassPosEvaluate::validPass(CGeoPoint candidate, CGeoPoint leaderPos,bool flat){
    //flat pass
    if(flat&&passTooClose(candidate,leaderPos,false)) return false;
    // if(flat&&passBlocked(candidate,leaderPos)) return false;
    //chip pass
    if(!flat&&chipInvalid(candidate,leaderPos)) return false;
    if(!flat&&!Utils::IsInField(candidate, 200)) return false;
    //common
    if(passBack(candidate,leaderPos, flat)) return false;
    //if(pass2lowThreat(candidate,leaderPos)) return false;
    // if(SkillChallenge2023 && passAcrossPenalty(candidate, leaderPos)) return false;
    return true;
}
bool CPassPosEvaluate::validSelfPass(CGeoPoint candidate, CGeoPoint leaderPos){
    if(candidate.dist(leaderPos)> PARAM::Field::PITCH_LENGTH/6) return false;
    if(passTooClose(candidate,leaderPos,true)) return false;
    if(!Utils::IsInField(candidate, 500)) return false;
    if(leaderPos.x() < PARAM::Field::PITCH_LENGTH/6 && candidate.x() < leaderPos.x()) return false;
    return true;
}

//wang lijie add, 生成任意球平传的候选点，平传后直接射门

std::vector<CGeoPoint> CPassPosEvaluate::generateFreeKickFlatPoints(CGeoPoint ballPos){
    vector<CGeoPoint> candidates;
    int upflag = ballPos.y() > 0 ? 1 : -1;

    // 中路传球直接射门传球点
    CGeoPoint p1 = CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 200, PARAM::Field::PENALTY_AREA_WIDTH/2 * upflag);
    CGeoPoint p2 = CGeoPoint(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 200, -PARAM::Field::PENALTY_AREA_WIDTH/2 * upflag);
    //CGeoPoint p3 = ballPos.x() > 700 ? CGeoPoint(ballPos.x() - 700, 0) : ballPos;
    CGeoPoint p3 = CGeoPoint(500, 0);

    // 获取四边形的边界
    double minX = std::min({p1.x(), p2.x(), p3.x(), ballPos.x()});
    double maxX = std::max({p1.x(), p2.x(), p3.x(), ballPos.x()});
    double minY = std::min({p1.y(), p2.y(), p3.y(), ballPos.y()});
    double maxY = std::max({p1.y(), p2.y(), p3.y(), ballPos.y()});

    // 计算区域的宽度和高度
    double width = maxX - minX;
    double height = maxY - minY;

    // 计算每个方向上的点数（开方取整）
    int numPointsX = std::sqrt(200);
    int numPointsY = 200 / numPointsX;

    // 计算每个方向上的步长
    double stepX = width / (numPointsX - 1);
    double stepY = height / (numPointsY - 1);

    // 在每个步长位置生成点
    for (int i = 0; i < numPointsX; ++i) {
        for (int j = 0; j < numPointsY; ++j) {
            double x = minX + i * stepX;
            double y = minY + j * stepY;
            CGeoPoint point(x, y);
            // 检查点是否在右下角或右上角的三角形区域内
            if (ballPos.y() > 0 && ballPos.x() > 200) {
                // 如果 ballPos.y() 大于0，选择右下角的三角形
                if (y <= (x - minX) * (maxY - minY) / (maxX - minX) + minY) {
                    candidates.push_back(point);
                }
            } 
            else if (ballPos.y() < 0 && ballPos.x() > 200){
                // 如果 ballPos.y() 小于0，选择右上角的三角形
                if (y >= (maxY - minY) * (1 - (x - minX) / (maxX - minX)) + minY) {
                    candidates.push_back(point);
                }
            }
        }
    }

    //边路渗透传球
    CGeoPoint p_R1 = CGeoPoint(4000, upflag * 2000);
    CGeoPoint p_R2 = CGeoPoint(4000, upflag * 4000);
    CGeoPoint p_R3 = CGeoPoint(5500, upflag * 2000);
    CGeoPoint p_R4 = CGeoPoint(5500, upflag * 4000);

    // 获取四边形的边界
    double minX_R = std::min({p_R1.x(), p_R2.x(), p_R3.x(), p_R4.x()});
    double maxX_R = std::max({p_R1.x(), p_R2.x(), p_R3.x(), p_R4.x()});
    double minY_R = std::min({p_R1.y(), p_R2.y(), p_R3.y(), p_R4.y()});
    double maxY_R = std::max({p_R1.y(), p_R2.y(), p_R3.y(), p_R4.y()});

    // 计算区域的宽度和高度
    double width_R = maxX_R - minX_R;
    double height_R = maxY_R - minY_R;

    // 计算每个方向上的点数（开方取整）
    int numPointsX_R = std::sqrt(30);
    int numPointsY_R = 30 / numPointsX_R;

    // 计算每个方向上的步长
    double stepX_R = width_R / (numPointsX_R - 1);
    double stepY_R = height_R / (numPointsY_R - 1);

    // 在每个步长位置生成点
    for (int i = 0; i < numPointsX_R; ++i) {
        for (int j = 0; j < numPointsY_R; ++j) {
            double x_R = minX_R + i * stepX_R;
            double y_R = minY_R + j * stepY_R;
            CGeoPoint point_R(x_R, y_R);
            candidates.push_back(point_R);
        }
    }
    // for(int i = 0; i < candidates.size(); i++){
    //     GDebugEngine::Instance()->gui_debug_x(candidates[i], COLOR_ORANGE);
    // }
    return candidates;
}

//wanglijie add, 生成劳塔罗的跑位接应卢卡库的候选点
std::vector<CGeoPoint> CPassPosEvaluate::generateLautaroWaitPoints(CGeoPoint LukakuStancePos){
    CGeoPoint p1 = CGeoPoint(2200, 0);
    CGeoPoint p2 = CGeoPoint(3900, 0);
    CGeoPoint p3 = CGeoPoint(2200, -1800);
    CGeoPoint p4 = CGeoPoint(3900, -1800);
    CGeoPoint p5 = CGeoPoint(2200, -2100);
    CGeoPoint p6 = CGeoPoint(5000, -2100);
    CGeoPoint p7 = CGeoPoint(3200, -3600);
    CGeoPoint p8 = CGeoPoint(5000, -3600); 
    CGeoPoint p9 = CGeoPoint(3200, 2100);
    CGeoPoint p10 = CGeoPoint(5000, 2100);
    CGeoPoint p11 = CGeoPoint(3200, 3600);
    CGeoPoint p12 = CGeoPoint(5000, 3600); 
    CGeoPoint p13 = CGeoPoint(2200, 1800);
    CGeoPoint p14 = CGeoPoint(3900, 1800);
    vector<CGeoPoint> candidates;
    std::vector<CGeoPoint> rectangle1 = generatePointsInRectangle(p1, p2, p3, p4, 50);
    std::vector<CGeoPoint> rectangle2 = generatePointsInRectangle(p5, p6, p7, p8, 50);
    std::vector<CGeoPoint> rectangle3 = generatePointsInRectangle(p9, p10, p11, p12, 50);
    std::vector<CGeoPoint> rectangle4 = generatePointsInRectangle(p1, p2, p13, p14, 50);

    

    candidates.insert(candidates.end(), rectangle1.begin(), rectangle1.end());
    candidates.insert(candidates.end(), rectangle2.begin(), rectangle2.end());
    candidates.insert(candidates.end(), rectangle3.begin(), rectangle3.end());
    candidates.insert(candidates.end(), rectangle4.begin(), rectangle4.end());


    return candidates;
}

//在矩形中随机产生点， wang lijie add
std::vector<CGeoPoint> CPassPosEvaluate::generatePointsInRectangle(CGeoPoint p1, CGeoPoint p2, CGeoPoint p3, CGeoPoint p4, int numPoints){
    std::vector<CGeoPoint> candidates;
    double minX = std::min({p1.x(), p2.x(), p3.x(), p4.x()});
    double maxX = std::max({p1.x(), p2.x(), p3.x(), p4.x()});
    double minY = std::min({p1.y(), p2.y(), p3.y(), p4.y()});
    double maxY = std::max({p1.y(), p2.y(), p3.y(), p4.y()});
    double stepX = (maxX - minX) / sqrt(numPoints); 
    double stepY = (maxY - minY) / sqrt(numPoints); 

    for(double x = minX; x <= maxX; x += stepX){
        for(double y = minY; y <= maxY; y += stepY){
            candidates.push_back(CGeoPoint(x, y));
        }
    }

    return candidates;
}