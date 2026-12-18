#include "mullerrun.h"
#include "staticparams.h"
#include "GDebugEngine.h"
#include "ShootRangeList.h"
#include "math.h"
#include "WorldModel.h"
#include "SkillUtils.h"
#include "parammanager.h"
#include "passposevaluate.h"

/*
 * TODO:
 * let pass favor better shooter
 * future task if had time: summarize run module to be an abstract class
*/

namespace{
bool OTHERPOS_DEBUG = false;
bool TIKI_TAKA = false;
const int ATTACK_AREA_NUM = 6;
const float pitchl = PARAM::Field::PITCH_LENGTH;//场地长
const float pitchw = PARAM::Field::PITCH_WIDTH;//场地宽
CGeoRectangle SUPPORT_AREA_LEFT(- pitchl / 4, 0, pitchl / 4, pitchw / 2);
CGeoRectangle THROUGH_AREA_LEFT(pitchl / 4, pitchw / 6, pitchl / 2 - 600, pitchw / 2);
CGeoRectangle SHOOT_AREA(pitchl / 4, -pitchw / 6, pitchl / 2 - PARAM::Field::PENALTY_AREA_DEPTH, pitchw / 6);
CGeoRectangle SAFE_AREA(-pitchl / 4, - pitchw / 2, pitchl / 4, pitchw / 2);
CGeoRectangle SUPPORT_AREA_RIGHT(- pitchl / 4, - pitchw / 2, pitchl / 4, 0);
CGeoRectangle THROUGH_AREA_RIGHT(pitchl / 4, - pitchw / 2, pitchl / 2 - 600, - pitchw / 6);
CGeoRectangle ATTACK_AREA[6] = {THROUGH_AREA_LEFT, THROUGH_AREA_RIGHT, SHOOT_AREA, SUPPORT_AREA_LEFT, SUPPORT_AREA_RIGHT, SAFE_AREA};
mullerRunProperties areaRawPoint[6];
}

MullerRun::MullerRun():_pVision(nullptr)
{
    ZSS::ZParamManager::instance()->loadParam(OTHERPOS_DEBUG, "Debug/OtherPos", false);
    ZSS::ZParamManager::instance()->loadParam(TIKI_TAKA, "Messi/TIKI_TAKA", false);
    for(int i = 0; i < ATTACK_AREA_NUM; i++)
    {
        areaRawPoint[i].pos = CGeoPoint((ATTACK_AREA[i]._point[0].x() + ATTACK_AREA[i]._point[2].x()) / 2, (ATTACK_AREA[i]._point[0].y() + ATTACK_AREA[i]._point[2].y()) / 2);
        areaRawPoint[i].areaNum = i;
        _runPos[i].pos = CGeoPoint((ATTACK_AREA[i]._point[0].x() + ATTACK_AREA[i]._point[2].x()) / 2, (ATTACK_AREA[i]._point[0].y() + ATTACK_AREA[i]._point[2].y()) / 2);
        _runPos[i].areaNum = i;
    }
//    supportMode = false;
}

void MullerRun::generateRunPos(const CVisionModule* pVision, const CGeoPoint& receiverPos, const CGeoPoint& leaderPos)
{
    _pVision = pVision;
    _ballPos = pVision->ball().Pos();
    _receiverPos = receiverPos;
    _leaderPos = leaderPos;

    adjustAreas();

    for(int i = 0; i < ATTACK_AREA_NUM; i++)
    {
        if(OTHERPOS_DEBUG)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,200),"Using Muller");
            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[0], ATTACK_AREA[i]._point[1], COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[1], ATTACK_AREA[i]._point[2], COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[2], ATTACK_AREA[i]._point[3], COLOR_WHITE);
            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[3], ATTACK_AREA[i]._point[0], COLOR_WHITE);
        }
        // GDebugEngine::Instance()->gui_debug_msg(_runPos[i].pos, QString("Muller Pos %1").arg(i).toLatin1(), COLOR_WHITE);
        selectBestPoint(i);
    }

    selectBestArea();
}

// 调整各区域划分
void MullerRun::adjustAreas()
{
    const MobileVisionT& ball = _pVision->ball();
    float bx = ball.X();
    float by = ball.Y();

    float widthLeft = pitchw / 2 - by;
    if(widthLeft < pitchw / 4)
        widthLeft = pitchw / 4;
    if(widthLeft > pitchw / 4 * 3)
        widthLeft = pitchw / 4 * 3;
    float widthRight = pitchw - widthLeft;
    float lenthSafe = pitchl / 24 * 5;
    float lenthSupport = pitchl / 4;
    float lenthThrough = pitchl / 2 - (bx + lenthSupport / 2) > 4000 ? 4000 : pitchl / 2 - (bx + lenthSupport / 2);
    float lenthShoot = pitchl / 2 - PARAM::Field::PENALTY_AREA_DEPTH - (bx + lenthSupport / 2) > pitchl / 2 - PARAM::Field::PENALTY_AREA_DEPTH ?
                     pitchl / 2 - PARAM::Field::PENALTY_AREA_DEPTH : pitchl / 2 - PARAM::Field::PENALTY_AREA_DEPTH - (bx + lenthSupport / 2);
    float widthShoot = PARAM::Field::PENALTY_AREA_WIDTH;
    float avoidThreshold = 150;
    float fix_shoot_x = pitchl / 2 - PARAM::Field::PENALTY_AREA_DEPTH - lenthSupport / 2 - 2000;
    float fix_defence_x = - pitchl / 2 + lenthSafe + lenthSupport / 2;
    float supportDiff = 1000;
    float baseX = 0;
    // Currently organized with 12000*9000 field. May need change to use on field with different size.
    if(bx < fix_defence_x) //in defend area
        baseX = fix_defence_x;
    else if(bx < fix_shoot_x) //in midfield
        baseX = bx;
    else if(bx <= fix_shoot_x + 2000){ //in front field, adjust so shoot area won't be too small
        baseX = fix_shoot_x;
        lenthShoot = 2000;
        lenthThrough = pitchl / 2 - (baseX + lenthSupport / 2);
    }
    else{
        baseX = fix_shoot_x;
        supportDiff = 0;
        lenthShoot = 2000;
        lenthThrough = pitchl / 2 - (baseX + lenthSupport / 2) - avoidThreshold;
    }

    SAFE_AREA = CGeoRectangle(baseX - lenthSupport / 2 -lenthSafe, - pitchw / 2 + avoidThreshold, baseX - lenthSupport / 2, pitchw / 2 - avoidThreshold);
    SUPPORT_AREA_LEFT = CGeoRectangle(baseX - lenthSupport / 2, pitchw / 2 - widthLeft + supportDiff, baseX + lenthSupport / 2, pitchw / 2 - avoidThreshold);
    THROUGH_AREA_LEFT = CGeoRectangle(baseX + lenthSupport / 2, widthShoot / 2 + avoidThreshold, baseX + lenthSupport / 2 + lenthThrough, pitchw / 2 - avoidThreshold);
    SUPPORT_AREA_RIGHT = CGeoRectangle(baseX - lenthSupport / 2, - pitchw / 2 + avoidThreshold, baseX + lenthSupport / 2, - pitchw / 2 + widthRight - supportDiff);
    THROUGH_AREA_RIGHT = CGeoRectangle(baseX + lenthSupport / 2, - pitchw / 2 + avoidThreshold, baseX + lenthSupport / 2 + lenthThrough, - widthShoot / 2 - avoidThreshold);
    SHOOT_AREA = CGeoRectangle(baseX + lenthSupport / 2, - widthShoot / 2 - avoidThreshold, baseX + lenthSupport / 2 + lenthShoot - avoidThreshold, widthShoot / 2 + avoidThreshold);

    ATTACK_AREA[0] = THROUGH_AREA_LEFT;
    ATTACK_AREA[1] = THROUGH_AREA_RIGHT;
    ATTACK_AREA[2] = SHOOT_AREA;
    ATTACK_AREA[3] = SUPPORT_AREA_LEFT;
    ATTACK_AREA[4] = SUPPORT_AREA_RIGHT;
    ATTACK_AREA[5] = SAFE_AREA;
}

// 挑选区域中的最佳点位
void MullerRun::selectBestPoint(int areaNum)
{
    // CGeoPoint bestPoint(9999,9999);
    // CGeoPoint backupPoint(9999,9999);
    // float bestScore = -9999;
    // float backupScore = -9999;
    // int catagoryOfPoint = 0;
    // float avoidBuffer = 1500;
    // float stripBuffer = 800;
    // bool inStripZone = false;
    // float step = 300;
    std::vector<float> passScore = PassPosEvaluate::instance()->evaluateFunc(areaRawPoint[areaNum].pos, _leaderPos, SUPPORT);
    std::vector<float> shootScore = PassPosEvaluate::instance()->evaluateFunc(areaRawPoint[areaNum].pos, _leaderPos, SHOOT);
    float score;
    int catagory;
    float compensate = 5;
    if(passScore.front() > shootScore.front() - compensate)
    {
        score = passScore.front();
        catagory = PASS;
    }
    else
    {
        score = shootScore.front();
        catagory = SHOOT;
    }
//     for (float bx = ATTACK_AREA[areaNum]._point[0].x() + 1; bx < ATTACK_AREA[areaNum]._point[2].x(); bx += step)
//     {
//         for (float by = ATTACK_AREA[areaNum]._point[0].y() + 1; by < ATTACK_AREA[areaNum]._point[2].y(); by += step)
//         {
//             CGeoPoint candidate(bx, by);
//             // Too close to Leader or Receiver
//             if(isInRangeOfPos(candidate, _receiverPos, avoidBuffer) || isInRangeOfPos(candidate, _leaderPos, avoidBuffer))
//                 continue;
//             // discount points in our penalty area
//             if(Utils::InOurPenaltyArea(candidate, 200))
//                 continue;

//             std::vector<CGeoPoint> pointList;
//             pointList.push_back(_receiverPos);
//             pointList.push_back(_leaderPos);
//             pointList.push_back(_ballPos);

//             for(int i = 0; i < pointList.size(); i++ ){
//                 if(pointList[i].dist(pointList[(i + 1) % pointList.size()]) < 300) continue;
//                 if(isInStripZone(candidate, pointList[i], pointList[(i + 1) % pointList.size()], stripBuffer)){
//                     inStripZone = true;
//                     break;
//                 }
//             }
//             if(inStripZone)
//             {
//                 inStripZone = false;
//                 continue;
//             }

// //            std::vector<float> posScores = evaluateFunc(_pVision,candidate); //zak change: run pos sync with receiver calculation
//             std::vector<float> passScore = TIKI_TAKA ? PassPosEvaluate::instance()->evaluateFunc(candidate, _leaderPos, SUPPORT) : PassPosEvaluate::instance()->evaluateFunc(candidate, _leaderPos, PASS);
//             std::vector<float> shootScore = PassPosEvaluate::instance()->evaluateFunc(candidate, _leaderPos, SHOOT);
//             float compensate = TIKI_TAKA ? 5 : 0;
//             float score;
//             int catagory;
//             if(passScore.front() > shootScore.front() - compensate)
//             {
//                 score = passScore.front();
//                 catagory = PASS;
//             }
//             else
//             {
//                 score = shootScore.front();
//                 catagory = SHOOT;
//             }
//             if(score > bestScore) {
//                 bestScore = score;
//                 bestPoint = candidate;
//                 catagoryOfPoint = catagory;
//             }
//             if(score > backupScore && score < bestScore) {
//                 backupScore = score;
//                 backupPoint = candidate;
//             }
//         }
//     }

    // areaRawPoint[areaNum].pos     = bestPoint;
    // areaRawPoint[areaNum].backupPos = backupPoint;
    areaRawPoint[areaNum].areaNum = areaNum;
    areaRawPoint[areaNum].score   = score;
    areaRawPoint[areaNum].isValid = true;
    areaRawPoint[areaNum].posCatagory = catagory;
}

//std::vector<float> MullerRun::evaluateFunc(const CVisionModule* pVision, const CGeoPoint& candidate)
//{
//    float defendDist = 800;
//    std::vector<int> enemyNearby;
//    int nearbyEnemyNum = WorldModel::Instance()->getEnemyAmountInArea(_avoidPos2, defendDist, enemyNearby);
//    supportMode = nearbyEnemyNum >= 2;
//    backPassMode = pVision->ball().X() < 0;
//    //Leader is defended by multiple enemies or is in backfield, provide support
//    if(supportMode || backPassMode)
//    {
//        if(OTHERPOS_DEBUG)
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,0),"Otherpos supporting mode");
//        // 1.与对方球门的距离
//        CGeoPoint goal = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
//        float distToGoal = (candidate - goal).mod() > Muller_Run_PARAM::maxDistToGoal ? Muller_Run_PARAM::maxDistToGoal : (candidate - goal).mod();
//        // 2.与球的距离
//        const MobileVisionT& ball = pVision->ball();
//        float distToBall = (candidate - ball.Pos()).mod() > Muller_Run_PARAM::maxDistToBall ? Muller_Run_PARAM::maxDistToBall : (candidate - ball.Pos()).mod();
//        // 3.与敌方的距离
//        float dist2Enemy = Muller_Run_PARAM::maxDist2Enemy;
//        std::vector<int> enemyNumVec;
//        int num = WorldModel::Instance()->getEnemyAmountInArea(candidate, Muller_Run_PARAM::maxDist2Enemy, enemyNumVec);
//        for (int i = 0; i < num; i++) {
//            if (dist2Enemy > candidate.dist(pVision->theirPlayer(enemyNumVec.at(i)).Pos())) {
//                dist2Enemy = candidate.dist(pVision->theirPlayer(enemyNumVec.at(i)).Pos());
//            }
//        }
//        // 4.与己方的距离
//        float dist2Teammate = Muller_Run_PARAM::maxDist2Teammate;
//        std::vector<int> teammateNumVec;
//        int num_friend = WorldModel::Instance()->getEnemyAmountInArea(candidate, Muller_Run_PARAM::maxDist2Teammate, teammateNumVec);
//        for (int i = 0; i < num_friend; i++) {
//            if (dist2Teammate > candidate.dist(pVision->ourPlayer(teammateNumVec.at(i)).Pos())) {
//                dist2Teammate = candidate.dist(pVision->ourPlayer(teammateNumVec.at(i)).Pos());
//            }
//        }
//        // 下底传中
//        bool sideOfPenalty = (candidate.x() < PARAM::Field::PITCH_LENGTH/2 && candidate.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500 &&
//                              (candidate.y() < -PARAM::Field::PENALTY_AREA_WIDTH / 2 || candidate.y() > PARAM::Field::PENALTY_AREA_WIDTH / 2));
//        bool inFrontOfPenalty = (candidate.x() < PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH && candidate.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 2500 &&
//                                candidate.y() > -PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() < PARAM::Field::PENALTY_AREA_WIDTH / 2);
//        float underPass =  sideOfPenalty || inFrontOfPenalty ? 1 : 0;

//        // 归一化处理
//        distToGoal = 1 - distToGoal/Muller_Run_PARAM::maxDistToGoal;
//        distToBall = distToBall/Muller_Run_PARAM::maxDistToBall;
//        dist2Enemy = dist2Enemy > Muller_Run_PARAM::maxDist2Enemy ? 1 : dist2Enemy / Muller_Run_PARAM::maxDist2Enemy;
//        dist2Teammate = dist2Teammate > Muller_Run_PARAM::maxDist2Teammate ? 1 : dist2Teammate / Muller_Run_PARAM::maxDist2Teammate;

//        std::vector<float> scores;
//        scores.push_back(7 * distToGoal +
//                         5 * distToBall +
//                         10 * dist2Enemy +
//                         15 * dist2Teammate +
//                         15 * underPass);
//        scores.push_back(7 * distToGoal);
//        scores.push_back(5 * distToBall);
//        scores.push_back(10 * dist2Enemy);
//        scores.push_back(15 * distToBall);
//        scores.push_back(15 * underPass);
//        return scores;
//    }
//    else {
//    // 1.与对方球门的距离
//    CGeoPoint goal = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
//    float distToGoal = (candidate - goal).mod() > Muller_Run_PARAM::maxDistToGoal ? Muller_Run_PARAM::maxDistToGoal : (candidate - goal).mod();

//    // 2.射门有效角度
//    float shootAngle = 0;
//    CShootRangeList shootRangeList(pVision, 0, candidate);
//    const CValueRangeList& shootRange = shootRangeList.getShootRange();
//    if (shootRange.size() > 0) {
//        auto bestRange = shootRange.getMaxRangeWidth();
//        if (bestRange && bestRange->getWidth() > PARAM::Field::BALL_SIZE + 50) {	// 要求射门空档足够大
//            shootAngle = bestRange->getWidth() > Muller_Run_PARAM::maxShootAngle ? Muller_Run_PARAM::maxShootAngle : bestRange->getWidth();
//        }
//    }

//    // 3.与球的距离
//    const MobileVisionT& ball = pVision->ball();
//    float distToBall = (candidate - ball.Pos()).mod() > Muller_Run_PARAM::maxDistToBall ? Muller_Run_PARAM::maxDistToBall : (candidate - ball.Pos()).mod();

//    // 4.到球门角度
//    CVector v2 = goal - candidate;
//    float angle2Goal = 0;
//    if (fabs(fabs(Utils::Normalize(v2.dir())) - PARAM::Math::PI / 4) < PARAM::Math::PI / 12) {
//        angle2Goal = PARAM::Math::PI / 12;
//    } else {
//        angle2Goal = fabs(fabs(Utils::Normalize(v2.dir())) - PARAM::Math::PI / 4);
//    }

//    // 5.距离敌方位置
//    float dist2Enemy = Muller_Run_PARAM::maxDist2Enemy;
//    std::vector<int> enemyNumVec;
//    int num = WorldModel::Instance()->getEnemyAmountInArea(candidate, Muller_Run_PARAM::maxDist2Enemy, enemyNumVec);
//    for (int i = 0; i < num; i++) {
//        if (dist2Enemy > candidate.dist(pVision->theirPlayer(enemyNumVec.at(i)).Pos())) {
//            dist2Enemy = candidate.dist(pVision->theirPlayer(enemyNumVec.at(i)).Pos());
//        }
//    }

//    // 6. predict their guard
//    float guardMinTime = 9999;
//    CGeoPoint p1(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), p2(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
//    CGeoSegment shootLine1(candidate, p1), shootLine2(candidate, p2);
//    CGeoPoint p = WorldModel::Instance()->penaltyIntersection(shootLine1),
//              q = WorldModel::Instance()->penaltyIntersection(shootLine2);
//    WorldModel::Instance()->normalizeCoordinate(p);
//    WorldModel::Instance()->normalizeCoordinate(q);
//    for(int i = 1; i < PARAM::Field::MAX_PLAYER; i++) {
//        const PlayerVisionT& enemy = pVision->theirPlayer(i);
//        if (!Utils::InTheirPenaltyArea(enemy.Pos(), 0) && Utils::InTheirPenaltyArea(enemy.Pos(), 50)) {
//            float pTime = WorldModel::Instance()->preditTheirGuard(enemy, p);
//            float qTime = WorldModel::Instance()->preditTheirGuard(enemy, q);
//            if (pTime < guardMinTime) {
//                guardMinTime = pTime;
//            }
//            if (qTime < guardMinTime) {
//                guardMinTime = qTime;
//            }
//        }
//    }
//    //7. sector behind enemy
//    float sectorScore;
//    float candiDir = Muller_Run_PARAM::maxSectorDir;
//    float candiDist = Muller_Run_PARAM::maxSectorDist;
//    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
//        if(pVision->theirPlayer(i).Valid()) {
//            const PlayerVisionT& enemy = pVision->theirPlayer(i);
//            float baseDir = (enemy.Pos() - ball.Pos()).dir();
//            float baseDist = enemy.Pos().dist(ball.Pos());
//            if (fabs(Utils::Normalize((candidate - ball.Pos()).dir() - baseDir)) < Muller_Run_PARAM::maxSectorDir && candidate.dist(ball.Pos()) > baseDist) {
//                candiDir = std::min(fabs(Utils::Normalize((candidate - ball.Pos()).dir() - baseDir)), double(candiDir));
//                candiDist = std::min(candidate.dist(ball.Pos()), double(candiDist));
//            }
//        }
//    }
//    // 下底传中
//    bool sideOfPenalty = (candidate.x() < PARAM::Field::PITCH_LENGTH/2 && candidate.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500 &&
//                          (candidate.y() < -PARAM::Field::PENALTY_AREA_WIDTH / 2 || candidate.y() > PARAM::Field::PENALTY_AREA_WIDTH / 2));
//    bool inFrontOfPenalty = (candidate.x() < PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH && candidate.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 2500 &&
//                            candidate.y() > -PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() < PARAM::Field::PENALTY_AREA_WIDTH / 2);
//    float underPass =  sideOfPenalty || inFrontOfPenalty ? 1 : 0;


//    // 归一化处理
//    distToGoal = 1 - distToGoal/Muller_Run_PARAM::maxDistToGoal;
//    shootAngle = shootAngle/Muller_Run_PARAM::maxShootAngle;
//    distToBall = distToBall/Muller_Run_PARAM::maxDistToBall;
//    angle2Goal = 1 - angle2Goal / Muller_Run_PARAM::maxAngle2Goal;
//    dist2Enemy = dist2Enemy > Muller_Run_PARAM::maxDist2Enemy ? 1 : dist2Enemy / Muller_Run_PARAM::maxDist2Enemy;
//    guardMinTime = guardMinTime > 999 ? 0 : guardMinTime > Muller_Run_PARAM::maxGuardTime ? 1.0 : guardMinTime / Muller_Run_PARAM::maxGuardTime;
//    sectorScore = candiDir / Muller_Run_PARAM::maxSectorDir * 0.3f + candiDist / Muller_Run_PARAM::maxSectorDist * 0.7f;

//    // 计算得分
//    std::vector<float> scores;
//    scores.push_back(Muller_Run_PARAM::weight1 * distToGoal +
//                     Muller_Run_PARAM::weight2 * shootAngle +
//                     Muller_Run_PARAM::weight3 * distToBall +
//                     Muller_Run_PARAM::weight4 * angle2Goal +
//                     Muller_Run_PARAM::weight5 * dist2Enemy +
//                     Muller_Run_PARAM::weight6 * guardMinTime +
//                     Muller_Run_PARAM::weight7 * sectorScore +
//                     Muller_Run_PARAM::weight8 * underPass);
//    scores.push_back(Muller_Run_PARAM::weight1 * distToGoal);
//    scores.push_back(Muller_Run_PARAM::weight2 * shootAngle);
//    scores.push_back(Muller_Run_PARAM::weight3 * distToBall);
//    scores.push_back(Muller_Run_PARAM::weight4 * angle2Goal);
//    scores.push_back(Muller_Run_PARAM::weight5 * dist2Enemy);
//    scores.push_back(Muller_Run_PARAM::weight6 * guardMinTime);
//    scores.push_back(Muller_Run_PARAM::weight7 * sectorScore);
//    scores.push_back(Muller_Run_PARAM::weight8 * underPass);
//    return scores;
//    }
//}

void MullerRun::selectBestArea()
{
    // for(int i = 0; i < 6; i++)
    //     _runPos[i] = areaRawPoint[i];

    std::vector<int> assignedArea;
    for(int i = 0; i < 6; i++){
        float bestScore = -9999;
        int bestAreaNum = -1;
        bool assigned = false;
        for(int k = 0; k < ATTACK_AREA_NUM; k++){
            for(int j = 0; j < assignedArea.size(); j++)
                if(k == assignedArea[j]){
                    assigned = true;
                    break;
                }
            if(assigned)
            {
                assigned = false;
                continue;
            }
            if(!judgeAreaValid(k))
                continue;
            float score = areaRawPoint[k].score;
            if(score > bestScore){
                bestScore = score;
                bestAreaNum = k;
            }
        }
        if(bestAreaNum == -1){
             //no available area
            if(OTHERPOS_DEBUG)
            {
                // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,2700),"No Available Area");
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,2700),QString("No Ideal Area").toLatin1());
            }
            int numToAssign = 6 - i;
            for(int j = 0; j < numToAssign; j++)
            {
                _runPos[i + j] = areaRawPoint[assignedArea[j]];
                _runPos[i + j].pos = _runPos[i + j].backupPos;
            }
        }
        else{
            _runPos[i] = areaRawPoint[bestAreaNum];
            assignedArea.push_back(bestAreaNum);
        }
        if(OTHERPOS_DEBUG){
//            GDebugEngine::Instance()->gui_debug_msg(_runPos[i].pos, QString("%1 %2").arg(_runPos[i].score).arg(i).toLatin1());
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,2000 - 100 * i), QString("%1 assigned").arg(bestAreaNum).toLatin1());
            std::string cat = _runPos[i].posCatagory == PASS ? "PASS" : "SHOOT";
            GDebugEngine::Instance()->gui_debug_msg(_runPos[i].pos, (cat + " score: " + std::to_string(_runPos[i].score)).c_str(), cat == "PASS" ? COLOR_ORANGE : COLOR_BLUE);
            GDebugEngine::Instance()->gui_debug_x(_runPos[i].pos, cat == "PASS" ? COLOR_ORANGE : COLOR_BLUE);
        }
    }
    assignedArea.clear();
}

bool MullerRun::judgeAreaValid(int areaNum)
{
    std::vector <int> ourNumVec;
    int num = WorldModel::Instance()->getOurAmountInArea(ATTACK_AREA[areaNum]._point[0].x(), ATTACK_AREA[areaNum]._point[2].x(), ATTACK_AREA[areaNum]._point[0].y(), ATTACK_AREA[areaNum]._point[2].y(), ourNumVec);
    if(areaNum == 3)// for back area, ignore backs
    {
        for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
        {
            if(_pVision->ourPlayer(i).Valid() && _pVision->ourPlayer(i).Pos().x() < -PARAM::Field::PITCH_LENGTH / 2 + PARAM::Field::PENALTY_AREA_DEPTH + 200)
                num--;
        }
    }
    // if(ATTACK_AREA[areaNum].HasPoint(_leaderPos))
    // {
    //     if(OTHERPOS_DEBUG)
    //         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,2200),QString("%1 invalid: has leader").arg(areaNum).toLatin1());
    //     return false;
    // }
    if(num >= 2)
    {
        if(OTHERPOS_DEBUG)
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,2500),QString("%1 invalid: has teammate").arg(areaNum).toLatin1());
        return false;
    }
    return true;
}

bool MullerRun::isInRangeOfPos(CGeoPoint &_pos1, CGeoPoint &_pos2, float threshold)
{
    if(_pos1.dist(_pos2) < threshold) return true;
    else return false;
}

bool MullerRun::isInStripZone(CGeoPoint &testPos, CGeoPoint &_pos1, CGeoPoint &_pos2, float threshold)
{
    CGeoLine testline(_pos1, _pos2);
    float stripWidth = threshold;

    if(testline.b() == 0){
        if(abs(testPos.x() - _pos1.x()) < stripWidth) return true;
        else return false;
    }
    else{
        float y = -testline.a() / testline.b() * testPos.x() - testline.c() / testline.b();
        if(abs(y - testPos.y()) < stripWidth) return true;
        else return false;
    }
}
