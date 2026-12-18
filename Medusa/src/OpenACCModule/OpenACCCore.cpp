#include "OpenACCCore.h"
#include <iostream>
#include <ctime>


typedef struct {
    bool passable;
    float flatVel1;
    float flatVel2;
} ResultType;


typedef struct {
    float passScore;
    float flatVel1;
    float flatVel2;
    Point p1;
    Point p2;
} ScoreType;

typedef struct {
    float flatTime1;
    float flatVel1;
    float flatTime2;
    float flatVel2;
} InfoType;

namespace{
    ACCCore::Player players_G[30];
    ACCCore::Player enemies_G[30];
    int _leader_G;
    Point _leaderPoint_G;
    Point trueLeaderPoint_G;
    Point _ballPoint_G;
}
//中间车 末尾车 撒点角度数 撒点距离数 撒点角度数 撒点距离数 （敌方车数） 
InfoType INFO[16][16][MAX_ANGLE_NUM][MAX_DIST_NUM][MAX_ANGLE_NUM][MAX_DIST_NUM]; //记录每个点的传球时间和传球力度
ResultType RESULT[16][16][MAX_ANGLE_NUM][MAX_DIST_NUM][MAX_ANGLE_NUM][MAX_DIST_NUM][16]; //记录传球路线安全性（对每一辆敌方车）
ScoreType SCORE[16][16][MAX_ANGLE_NUM][MAX_DIST_NUM][MAX_ANGLE_NUM][MAX_DIST_NUM]; //记录传球点评分


namespace PASS_PARAM_NEW{
    const float WpassAngle = 0.2;//0.2
    const float WturnAngle = 0.05 * 0;
    const float Wdist = 0.05;
    const float WdistToPassLine1 = 0.2;
    const float WclosestToP1 = 0.2 ;
    const float WdistToPassLine2 = 0.2;
    const float WclosestToP2 = 0.2 ;
    const float Wdef = 0.4;
    const float Wrefrac = 0.1;//0.1

    // newly added
    const float WenemyToLeader = 0.05;
    const float WmakeProgress = 0.3;
    const float Wtotal = WpassAngle + WturnAngle + Wdist + WdistToPassLine1 + WclosestToP1 + WdistToPassLine2 + WclosestToP2 + Wdef + Wrefrac + WenemyToLeader + WmakeProgress;
}

ACCCore::ACCCore(){

    show_heatmap = false;
    show_shoot_pos = true;
    show_other_pos_score = false;
    show_other_pos_score_2 = false;
    show_free_kick_pos = false;
    show_pass_points = true;
    show_pass_lines = false;
    show_run_pos = false;
    show_result_info = false;
    show_selfpass_debug = false;
    show_selfpass_points = true;
    showWeightNum = 0;
    FREE_KICK_DEBUG = false;
    IGNORE_THEIR_GUARD = true;
    saveData = false;

    close_thread = 500;
    far_thread = 3000;
}

ACCCore::~ACCCore(){
    //free memory
}


void ACCCore::uselessFun(){    

}

void ACCCore::update_host(){
   #pragma acc update self(SCORE[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM])
    ; 
}

void ACCCore::update_device(){

    for (int i=0; i<16; i++){
        players_G[i] = players[i];
        enemies_G[i] = enemies[i];
    }
    _leader_G =  _leader;
    _leaderPoint_G = _leaderPoint;
    trueLeaderPoint_G = trueLeaderPoint;
    _ballPoint_G = _ballPoint;
    
    #pragma acc update device(players_G[0:16], enemies_G[0:16], _leader_G, _leaderPoint_G, trueLeaderPoint_G, _ballPoint_G)
    ;
}

void ACCCore::init_data(){
    #pragma acc enter data create(players_G[0:16], enemies_G[0:16], _leader_G, _leaderPoint_G, trueLeaderPoint_G, _ballPoint_G, RESULT[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:16], SCORE[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM], INFO[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM])
    ;
}

void ACCCore::exit_data(){
    // #pragma acc exit data copyout()
    // ;
}


#pragma acc routine seq
float ACCCore::vectorDir(Vector v){
    return atan2(v.y, v.x);
}

#pragma acc routine seq
bool ACCCore::passPossible(int shooter, int receiver){
    return edges[shooter][receiver].isValid;
}


#pragma acc routine seq
bool ACCCore::isInPenalty(Point p, float buffer) {
    return (p.x < -PITCH_LENGTH_A/2 + PENALTY_LENGTH_A + buffer && p.x > -PITCH_LENGTH_A/2 &&
            p.y > -PENALTY_WIDTH_A/2 - buffer && p.y < PENALTY_WIDTH_A/2 + buffer) ||
           (p.x > PITCH_LENGTH_A/2 - PENALTY_LENGTH_A - buffer && p.x < PITCH_LENGTH_A/2 &&
            p.y > -PENALTY_WIDTH_A/2 - buffer && p.y < PENALTY_WIDTH_A/2 + buffer);
}

#pragma acc routine seq
bool ACCCore::isInField(Point p, float buffer) {
    return (p.x > -PITCH_LENGTH_A / 2 + buffer && p.x < PITCH_LENGTH_A / 2 - buffer
            && p.y < PITCH_WIDTH_A / 2 - buffer && p.y > -PITCH_WIDTH_A / 2 + buffer);
}

#pragma acc routine seq
bool ACCCore::isInEnemy(Point p1, Point p2, float buffer) {
    bool ret = ((p1.x-p2.x)*(p1.x-p2.x)+(p1.y-p2.y)*(p1.y-p2.y)) < (buffer*buffer);
    return ret;
}

#pragma acc routine seq
bool ACCCore::isOutOfLimit(const float value, const float upLimit, const float lowLimit, const float range){
    return (value > upLimit*(1-range) || value < lowLimit*(1+range));
}

#pragma acc routine seq
float ACCCore::vectorMod(Vector v)
{   
    return sqrt(v.x*v.x + v.y*v.y);
}

#pragma acc routine seq
float ACCCore::vectorMulti(Vector v1, Vector v2)
{   
    return v1.x*v2.x + v1.y*v2.y;
}

#pragma acc routine seq
float ACCCore::vectorAngle(Vector v1, Vector v2){
    return acos(vectorMulti(v1, v2)/(vectorMod(v1)*vectorMod(v2)));
}

#pragma acc routine seq
float ACCCore::Dist(Point p1,Point p2)
{
    return sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
}


#pragma acc routine seq
float ACCCore::flatSlideTime(const float startVel, const float slideAcc){
    if(startVel < 0.0)
        return 0.0;
    return (startVel * FLAT_SLIDE_RATIO / slideAcc);
}

#pragma acc routine seq
float ACCCore::flatRollTime(const float startVel, const float rollAcc){
    if(startVel < 0.0)
        return 0.0;
    return (startVel * FLAT_ROLL_RATIO / rollAcc);
}


#pragma acc routine seq
float ACCCore::flatRollDist(const float startVel, const float rollAcc){
    if (startVel < 0.0)
        return 0.0;
    return (pow(startVel * FLAT_ROLL_RATIO, 2.0) / (2.0 * rollAcc));
}

#pragma acc routine seq
float ACCCore::flatSlideDist(const float startVel, const float slideAcc){
    if (startVel < 0.0)
        return 0.0;
    return ((pow(startVel, 2.0)-pow(startVel * FLAT_ROLL_RATIO, 2.0)) / (2.0 * slideAcc));
}

#pragma acc routine seq
float ACCCore::flatStopTime(const float startVel, const float slideAcc, const float rollAcc){
    return flatSlideTime(startVel, slideAcc) + flatRollTime(startVel, rollAcc);
}

#pragma acc routine seq 
void ACCCore::compute_motion_1d_copy(float x0, float v0, float v1, float a_max, float d_max,
                                       float v_max, float a_factor, float &traj_time)
{
    float traj_time_acc, traj_time_dec, traj_time_flat;
    traj_time_acc = traj_time_dec = traj_time_flat = 0.0;
    if ((x0 == 0 && v0 == v1) || fabs(x0)>=99999 || fabs(v0)>=99999 || fabs(v1)>=99999) {
        traj_time = 0;
        return;
    }

    a_max /= a_factor;
    d_max /= a_factor;

    float accel_dist_to_v1 = fabs((v1 + v0) / 2.0) * fabs(v1 - v0) / a_max;
    float decel_dist_to_v1 = fabs((v0 + v1) / 2.0) * fabs(v0 - v1) / d_max;

    float period = 1 / 40.0;

    if (accel_dist_to_v1 > fabs(x0)) {
        traj_time_acc = (sqrt(v0 * v0 + 2 * a_max * fabs(x0)) - fabs(v0)) / a_max;
        traj_time_dec = 0.0;
    }

    else {
        traj_time_acc = (sqrt((d_max * v0 * v0 + a_max * (v1 * v1 + 2 * d_max * fabs(x0))) / (a_max + d_max)) - fabs(v0)) / a_max;
        if (traj_time_acc < 0.0)
            traj_time_acc = 0;
        traj_time_dec = ((fabs(v0) - fabs(v1)) + a_max * traj_time_acc) / d_max;
    }


    if (traj_time_acc * a_max + fabs(v0) > v_max) {
        float dist_without_flat = (v_max * v_max - v0 * v0) / (2 * a_max) + (v_max * v_max - v1 * v1) / (2 * d_max);
        traj_time_flat = (fabs(x0) - dist_without_flat) / v_max;
    }
    else {
        traj_time_flat = 0;
    }

    if (FRAME_PERIOD * a_max + fabs(v0) > v_max && traj_time_flat > period) {
        traj_time = traj_time_flat + traj_time_dec;
    }
    else if (traj_time_acc < period && traj_time_dec < 0.00001) {
        traj_time = traj_time_acc;
    }
    else if (traj_time_acc < period && traj_time_dec > 0.0) {
        traj_time = traj_time_dec;
    }
    else {
        traj_time = traj_time_acc + traj_time_flat / 1.1 + traj_time_dec / 1.1;
    }
}

// 计算一维空间给定初始速度零速到点时间
#pragma acc routine seq
void ACCCore::compute_motion_1d(float x0, float v0, float v1, float a_max, float d_max,
                                       float v_max, float a_factor, float &traj_time)
{
    // if ((v0==0)||!(v0==0)) {
    //     return;
    // }
    // return;
    float traj_time_acc, traj_time_dec, traj_time_flat;
    traj_time_acc = traj_time_dec = traj_time_flat = 0.0;
    if ((x0 == 0 && v0 == v1) || fabs(x0)>=99999 || fabs(v0)>=99999 || fabs(v1)>=99999) {
        traj_time = 0;
        return;
    }

    a_max /= a_factor;
    d_max /= a_factor;

    float accel_dist_to_v1 = fabs((v1 + v0) / 2.0) * fabs(v1 - v0) / a_max;
    float decel_dist_to_v1 = fabs((v0 + v1) / 2.0) * fabs(v0 - v1) / d_max;

    float period = 1 / 40.0;

    if (v0 * x0 > 0 || (fabs(v0) > fabs(v1) && decel_dist_to_v1 > fabs(x0))) {
        float time_to_stop = fabs(v0) / (d_max);
        float x_to_stop = v0 * v0 / (2.0 * d_max);

        if (v0 >= 0) 
            x_to_stop = fabs(x_to_stop);
        else 
            x_to_stop = - fabs(x_to_stop);

        // compute_motion_1d_copy(x0 + copysign(x_to_stop, v0), 0.0F, v1, a_max * a_factor, d_max * a_factor, v_max, a_factor, traj_time);
        compute_motion_1d_copy(x0 + x_to_stop, 0.0F, v1, a_max * a_factor, d_max * a_factor, v_max, a_factor, traj_time);
        traj_time += time_to_stop;
        traj_time /= 1.25;
        return;
    }

    if (fabs(v0) > fabs(v1)) {
        traj_time_acc = (sqrt((d_max * v0 * v0 + a_max * (v1 * v1 + 2 * d_max * fabs(x0))) / (a_max + d_max)) - fabs(v0)) / a_max;

        if (traj_time_acc < 0.0)
            traj_time_acc = 0;
        traj_time_dec = ((fabs(v0) - fabs(v1)) + a_max * traj_time_acc) / d_max;
    }

    else if (accel_dist_to_v1 > fabs(x0)) {
        traj_time_acc = (sqrt(v0 * v0 + 2 * a_max * fabs(x0)) - fabs(v0)) / a_max;
        traj_time_dec = 0.0;
    }

    else {
        traj_time_acc = (sqrt((d_max * v0 * v0 + a_max * (v1 * v1 + 2 * d_max * fabs(x0))) / (a_max + d_max)) - fabs(v0)) / a_max;
        if (traj_time_acc < 0.0)
            traj_time_acc = 0;
        traj_time_dec = ((fabs(v0) - fabs(v1)) + a_max * traj_time_acc) / d_max;
    }


    if (traj_time_acc * a_max + fabs(v0) > v_max) {
        float dist_without_flat = (v_max * v_max - v0 * v0) / (2 * a_max) + (v_max * v_max - v1 * v1) / (2 * d_max);
        traj_time_flat = (fabs(x0) - dist_without_flat) / v_max;
    }
    else {
        traj_time_flat = 0;
    }

    if (FRAME_PERIOD * a_max + fabs(v0) > v_max && traj_time_flat > period) {
        traj_time = traj_time_flat + traj_time_dec;
    }
    else if (traj_time_acc < period && traj_time_dec < 0.00001) {
        traj_time = traj_time_acc;
    }
    else if (traj_time_acc < period && traj_time_dec > 0.0) {
        traj_time = traj_time_dec;
    }
    else {
        traj_time = traj_time_acc + traj_time_flat / 1.1 + traj_time_dec / 1.1;
    }
}

// 计算二维空间给定初始速度零速到点时间
#pragma acc routine seq
float ACCCore::predictedTime(float x0, float y0, float x1, float y1, float vx, float vy, bool isTheir) {
    float timeX = 0.0;
    float timeY = 0.0;
    float Angle = atan2(vy+1e-5, vx+1e-5) - atan2(y0 - y1+1e-5, x0 - x1+1e-5);
    float Speed = sqrt(double(vx * vx + vy * vy));
    vx = Speed * cos((Angle)); //沿着球线
    vy = Speed * sin(double(Angle)); //切着球线

    float maxAcc, maxDec, maxSpeed;
    if(isTheir) {
        maxAcc = THEIR_MAX_ACC;
        maxDec = THEIR_MAX_DEC;
        maxSpeed = THEIR_MAX_SPEED;
    } else {
        maxAcc = OUR_MAX_ACC;
        maxDec = OUR_MAX_DEC;
        maxSpeed = OUR_MAX_SPEED;
    }
    compute_motion_1d(sqrt((x1-x0)*(x1-x0)+(y1-y0)*(y1-y0)), vx, 0.0F, maxAcc, maxDec, maxSpeed, 1.5F, timeX);
    compute_motion_1d(0, vy, 0.0, maxAcc, maxDec, maxSpeed, 1.5, timeY);
    if (timeX < 1e-5 || timeX > 50) timeX = 0;
    if (timeY < 1e-5 || timeY > 50) timeY = 0;
    //printf("(x0,y0):(%f,%f) (x1,y1):(%f,%f) (vx,vy):(%f,%f) (tX,tY):(%f,%f)\n",x0,y0,x1,y1,vx,vy,timeX,timeY);
    return (timeX > timeY ? timeX : timeY);
}


#pragma acc routine seq
float ACCCore::minEnermyDistToPoint(Point point, Player enemies[]){
    int n = PLAYER_NUM_A; 
    float minDis = 9999;
    Vector pToEnemy;
    for (int i=0; i<n; i++){
        if (enemies[i].isValid){
            pToEnemy.x = enemies[i].Pos.x - point.x;
            pToEnemy.y = enemies[i].Pos.y - point.y;
            float dis = vectorMod(pToEnemy);
            if (dis < minDis) minDis = dis;
        }
    }
    return minDis;
}

#pragma acc routine seq
float ACCCore::enemyDistToLine(Point point1, Point point2, Point enemyPos){
    Vector p1ToEnemy, p1ToP2, enemyToP2;
    p1ToEnemy.x = enemyPos.x - point1.x;
    p1ToEnemy.y = enemyPos.y - point1.y;
    p1ToP2.x = point2.x - point1.x;
    p1ToP2.y = point2.y - point1.y;
    enemyToP2.x = point2.x - enemyPos.x;
    enemyToP2.y = point2.y - enemyPos.y;

    float toEnemyDist = fmax(vectorMod(p1ToEnemy), vectorMod(enemyToP2));
    float dis = vectorMod(p1ToEnemy) * fabs(sin(acos(vectorMulti(p1ToEnemy, p1ToP2)/(vectorMod(p1ToEnemy) * vectorMod(p1ToP2)))));
    // if (toEnemyDist > vectorMod(p1ToP2)*1) dis = 9999;
    // std::cout<<toEnemyDist<<"**"<<vectorMod(p1ToP2)<<std::endl;
    return dis;
}


#pragma acc routine seq
float ACCCore::minEnermyDistToPassLine(Point point1, Point point2, Player enemies[]){
    int n = PLAYER_NUM_A; 
    float minDis = 9999;
    for (int i=0; i<n; i++){
        if (enemies[i].isValid){
            Point enemyPos = enemies[i].Pos;
            float dis = enemyDistToLine(point1, point2, enemyPos);
            if (dis < minDis) minDis = dis;
        }
    }
    return minDis;
}

#pragma acc routine seq
float ACCCore::flatMoveDist(const float startVel, const float time, const float slideAcc, const float rollAcc){
    float moveDist = 0;
    float slidingTime = flatSlideTime(startVel, slideAcc);
    float totalTime = flatStopTime(startVel, slideAcc, rollAcc);
    if(time > totalTime)
        moveDist = flatRollDist(startVel, rollAcc) + flatSlideDist(startVel, slideAcc);
    else if(time < slidingTime)
        moveDist = startVel * time - 0.5 * slideAcc * pow(time, 2.0);
    else {
        float slideDist = (pow(startVel, 2.0) - pow(startVel * FLAT_ROLL_RATIO, 2.0)) / (2.0 * slideAcc);
        float rollStartVel = startVel * FLAT_ROLL_RATIO;
        float rollTime = time - slidingTime;
        float rollDist = rollStartVel * rollTime - 0.5 * rollAcc * pow(rollTime, 2.0);
        moveDist = slideDist + rollDist;
    }
    return moveDist;
}

// #pragma acc routine seq
// ACCCore::Point ACCCore::projectionPointToLine(Point LP1, Point LP2, Point P) {
//     Point result;
//     if (LP2.x == LP1.x) {
//         result.x = LP1.x;
//         result.y = P.y;
//     } else {
//         // 如果该线段不平行于X轴也不平行于Y轴，则斜率存在且不为0。设线段的两端点为pt1和pt2，斜率为：
//         float k = (LP2.y - LP1.y) / (LP2.x - LP1.x);
//         // 该直线方程为:                  y = k* ( x - pt1.x) + pt1.y
//         // 其垂线的斜率为 -1/k,垂线方程为:  y = (-1/k) * (x - point.x) + point.y
//         // 联立两直线方程解得:
//         result.x = (k * k * LP1.x + k * (P.y - LP1.y) + P.x) / (k * k + 1);
//         result.y = k * (result.x - LP1.x) + LP1.y;
//     }
//     return result;
// }


//  给定球花定时间走一定距离需要的初速度 
#pragma acc routine seq
float ACCCore::calculateFlatVel(float distance, float interTime, bool isSim)
{
    float ballSlidAcc = (isSim ? SLIDING_FRACTION_SIM : SLIDING_FRACTION_REAL) / 2;
    float ballRollAcc = (isSim ? ROLLING_FRACTION_SIM : ROLLING_FRACTION_REAL) / 2;
    const float minPassVel = sqrt(ballRollAcc * distance);
    float passVel = fmax(((float)(distance + 1.0/2.0*ballRollAcc*interTime*interTime)) / interTime, minPassVel);
    passVel /= FLAT_ROLL_RATIO;
    return passVel;
}

#pragma acc routine seq
float ACCCore::calculateChipVel(float distance, float interTime, bool isSim)
{
    float passVel = 0;
    float chipDist = distance * CHIP_DIST_RATIO;
    passVel = chipDist / CHIP_LENGTH_RATIO;
    passVel = passVel > MAX_CHIP_VEL ? MAX_CHIP_VEL : passVel;
    passVel = passVel < MIN_CHIP_VEL ? MIN_CHIP_VEL : passVel;
    return passVel;
}

#pragma acc routine seq
bool ACCCore::predictedFlatInterTime(Point mePoint, Point ballPoint, Vector meVel, Vector ballVel,
                                            float ballArriveTime, Point* interceptPoint, float* interTime,
                                            float responseTime, bool isTheir, bool isSim) {
    //meVel.x=0;
    //meVel.y=0;
    float ballRollAcc = (isSim ? ROLLING_FRACTION_SIM : ROLLING_FRACTION_REAL) / 2;
    float ballSlideAcc = (isSim ? SLIDING_FRACTION_SIM : SLIDING_FRACTION_REAL) / 2;
    float originVel = sqrt(ballVel.x * ballVel.x + ballVel.y * ballVel.y);
    float maxMoveTime = flatStopTime(originVel, ballSlideAcc, ballRollAcc);
    float testMoveDist = 0;
    float testMoveTime = 0;
    Point testPoint = ballPoint;
    bool canInter = false;
    bool safeFlag = true;
    float adjustLength = 0, interT=INITIAL_VALUE;
    for (testMoveTime = 0; testMoveTime < maxMoveTime; testMoveTime += STEP_TIME ) {
        testMoveDist = flatMoveDist(originVel, testMoveTime, ballSlideAcc, ballRollAcc);
        // 计算截球点
        testPoint.x = ballPoint.x + testMoveDist * ballVel.x / originVel;
        testPoint.y = ballPoint.y + testMoveDist * ballVel.y / originVel;
        // 对敌方截球点进行特殊处理
//        if(isTheir) {
//            Vector adjustDir;
//            adjustDir.x = mePoint.x - testPoint.x;
//            adjustDir.y = mePoint.y - testPoint.y;
//            adjustLength = sqrt(adjustDir.x * adjustDir.x + adjustDir.y * adjustDir.y);
//            testPoint.x += adjustDir.x / adjustLength * (AVOID_DIST>adjustLength?adjustLength:AVOID_DIST);
//            testPoint.y += adjustDir.y / adjustLength * (AVOID_DIST>adjustLength?adjustLength:AVOID_DIST);
//        }
        if(isInPenalty(testPoint, PENALTY_BUFFER))
            continue;
        if (!isInField(testPoint, FIELD_BUFFER)){
            canInter = false;
            break;
        }
        if(testMoveTime >= STEP_TIME * 3 && isTheir && isInEnemy(testPoint,mePoint,SAFE_DIST)){
            safeFlag = false;
            break;
        }
        // 计算截球时间
        interT = predictedTime(mePoint.x, mePoint.y, testPoint.x, testPoint.y, meVel.x, meVel.y, isTheir);
        if(interT + responseTime < testMoveTime){
            canInter = true;
            break;
        }
    }

    if(!safeFlag){
        interceptPoint->x = INITIAL_VALUE;
        interceptPoint->y = INITIAL_VALUE;
        *interTime = 0;
        return true;
    }
    // 无法截球
    if(!canInter) {
        interceptPoint->x = INITIAL_VALUE;
        interceptPoint->y = INITIAL_VALUE;
        *interTime = INITIAL_VALUE;
        return false;
    }
    // 能够截球计算截球时间和截球点
    *interceptPoint = testPoint;
    *interTime = interT;
    return true;
}

#pragma acc routine seq
bool ACCCore::predictedChipInterTime(Point mePoint, Point ballPoint, Vector meVel, Vector ballVel,
                                            const float ballArriveTime, Point* interceptPoint, float* interTime,
                                            float responseTime, bool isTheir, bool isSim) {
    float chipVel = sqrt(ballVel.x * ballVel.x + ballVel.y * ballVel.y);
    float meArriveTime = INITIAL_VALUE;
    float ballAcc = (isSim ? ROLLING_FRACTION_SIM : ROLLING_FRACTION_REAL) / 2.0;
    float ballAccSecondJump = 0;
    float stepTime = 0.05;
    float testBallLength = 0;
    Point testPoint = ballPoint;

    // 挑球第一段的时间, 单位s
    float time_1 = 2.0 * chipVel * sin(CHIP_FIRST_ANGLE) / 1000.0 / G;
    // 挑球第一段的距离, 单位m
    float length_1 = 1.0 / 2 * G * time_1 * time_1 / tan(CHIP_FIRST_ANGLE);
    // 挑球第二段的距离, 单位m
    float length_2 = (CHIP_LENGTH_RATIO - 1.0) * length_1;
    // 挑球第二段的时间, 单位s
    float time_2 = sqrt(2 * length_2 * tan(CHIP_SECOND_ANGLE) / G); // 单位s
    // 挑球第一二段的距离, 单位mm
    length_1 *= 1000;
    length_2 *= 1000;
    // 可以开始截球的起始距离
    float jumpDist = 0;
    // 可以开始截球的起始速度
    float moveVel = 0;
    // 可以开始截球的起始时刻
    float ballDropTime = 0;
    // 球滚动的最大时间
    float max_time = 0;
    if(isTheir) {
        jumpDist = length_1;
        moveVel = length_2 / time_2;
        ballDropTime = time_1;
        max_time = time_2 + chipVel * chipVel * CHIP_VEL_RATIO / 980 / ballAcc;
    } else {
        jumpDist = length_1 + length_2;
        moveVel = chipVel * chipVel * CHIP_VEL_RATIO / 980;
        ballDropTime = time_1 + time_2;
        max_time = moveVel / ballAcc;
    }

    bool canInter = true, theirCanTouch = false, isSecondJump = true;
    float afterArrivedTime = 0, secondJumpDist = 0, secondJumpTime = 0, secondJumpVelLeft = 0;
    while (afterArrivedTime < max_time) {
        Vector direc;
        if(isTheir) {
            if(isSecondJump) {
                testBallLength = jumpDist + moveVel * afterArrivedTime;
                if(testBallLength > length_1 + length_2) {
                    secondJumpDist = length_2;
                    secondJumpTime = time_2;
                    secondJumpVelLeft = chipVel * chipVel * CHIP_VEL_RATIO / 980;
                    isSecondJump = false;
                }
            }
            else {
                testBallLength = jumpDist + secondJumpDist + (secondJumpVelLeft * (afterArrivedTime - secondJumpTime) - 0.5 * ballAcc * (afterArrivedTime - secondJumpTime) * (afterArrivedTime - secondJumpTime));
            }
        }
        else {
            testBallLength = jumpDist + (moveVel * afterArrivedTime - 0.5 * ballAcc * afterArrivedTime * afterArrivedTime);
        }

        direc.x = testBallLength * ballVel.x / chipVel;
        direc.y = testBallLength * ballVel.y / chipVel;
        testPoint.x = ballPoint.x + direc.x;
        testPoint.y = ballPoint.y + direc.y;

        if(isTheir) {
            if(sqrt((mePoint.x - testPoint.x) * (mePoint.x - testPoint.x) + (mePoint.y - testPoint.y) * (mePoint.y - testPoint.y)) <PLAYER_SIZE_A * 1.2) {
                theirCanTouch = true;
                break;
            } else {
                Vector adjustDir;
                adjustDir.x = mePoint.x - testPoint.x;
                adjustDir.y = mePoint.y - testPoint.y;
                float length = sqrt(adjustDir.x * adjustDir.x + adjustDir.y * adjustDir.y);
                adjustDir.x /= length;
                adjustDir.y /= length;
                testPoint.x += adjustDir.x *PLAYER_SIZE_A;
                testPoint.y += adjustDir.y *PLAYER_SIZE_A;
            }
        }

        meArriveTime = predictedTime(mePoint.x, mePoint.y, testPoint.x, testPoint.y, meVel.x, meVel.y, isTheir);

        if(meArriveTime < 0.10) meArriveTime = 0;

        if(isInPenalty(testPoint, 200)) {
            afterArrivedTime += stepTime;
            continue;
        }
        if (!isInField(testPoint)) {
            canInter = false;
            break;
        }
        if(meArriveTime + responseTime < ballDropTime + afterArrivedTime) {
            break;
        }
        afterArrivedTime += stepTime;
    }

    if(!canInter || (CAN_NOT_GET_STOP_BALL && afterArrivedTime >= max_time)){
        interceptPoint->x = INITIAL_VALUE;
        interceptPoint->y = INITIAL_VALUE;
        *interTime = INITIAL_VALUE;
        return false;
    }
    *interceptPoint = testPoint;
    *interTime = predictedTime(mePoint.x, mePoint.y, testPoint.x, testPoint.y, meVel.x, meVel.y, isTheir);
    *interTime = *interTime > ballDropTime ? *interTime : ballDropTime;


    if(theirCanTouch){
        *interTime = 0.0;
    }

    return true;
}



//计算球到目标点前会不会被该敌方车截取
#pragma acc routine seq
bool ACCCore::flatSecurityCheck(double & theirTime, Point mePoint, Point ballPoint, Point target, Vector meVel, Vector ballVel,
                                       int enemyRole, float responseTime,
                                       float ignoreCloseEnemyDist, bool ignoreTheirGoalie, bool ignoreTheirGuard,
                                       bool isSim){
    Point passLine;
    theirTime = 100;
    float ballSpeed = sqrt(ballVel.x * ballVel.x + ballVel.y * ballVel.y);
    passLine.x = target.x - ballPoint.x;
    passLine.y = target.y - ballPoint.y;
    float passLineDist = sqrt(passLine.x * passLine.x + passLine.y * passLine.y);
    float passLineDir = atan2(passLine.y+1e-5, passLine.x+1e-5);
    float ballRollAcc = (isSim ? ROLLING_FRACTION_SIM : ROLLING_FRACTION_REAL) / 2;
    float ballSlideAcc = (isSim ? SLIDING_FRACTION_SIM : SLIDING_FRACTION_REAL) / 2;
    // if(Dist(mePoint, ballPoint) < ignoreCloseEnemyDist && !isInPenalty(mePoint, 0))
    //     return true;

    // Point pedal = projectionPointToLine(ballPoint, target, mePoint);

    Point pedal;
    if (target.x == ballPoint.x) {
        pedal.x = ballPoint.x;
        pedal.y = mePoint.y;
    } else {
        // 如果该线段不平行于X轴也不平行于Y轴，则斜率存在且不为0。设线段的两端点为pt1和pt2，斜率为：
        float k = (target.y - ballPoint.y) / (target.x - ballPoint.x);
        // 该直线方程为:                  y = k* ( x - pt1.x) + pt1.y
        // 其垂线的斜率为 -1/k,垂线方程为:  y = (-1/k) * (x - point.x) + point.y
        // 联立两直线方程解得:
        pedal.x = (k * k * ballPoint.x + k * (mePoint.y - ballPoint.y) + mePoint.x) / (k * k + 1);
        pedal.y = k * (pedal.x - ballPoint.x) + ballPoint.y;
    }

    // Pedals.push_back(pedal);

    if(pedal.x > fmin(ballPoint.x,target.x) && pedal.x < fmax(ballPoint.x,target.x)){
        // Pedals.push_back(pedal);
        if(Dist(mePoint, pedal) < SAFE_DIST ) return false;
    }
    else{
        if(fmin(Dist(mePoint,ballPoint),Dist(mePoint,target)) < SAFE_DIST ) return false;
    }
    // if (enemyDistToLine(ballPoint, target, mePoint) < SAFE_DIST ){
    //     return false;
    // }
    // if(fmin(Dist(mePoint,ballPoint),Dist(mePoint,target)) < SAFE_DIST ) 
    //     return false;

    if(enemyRole == 1 && ignoreTheirGoalie) return true;
    if(enemyRole == 2 && ignoreTheirGuard) return true;
    float ballMoveTime = 0;
    // 以0.2s为步长计算一次状态
    while(1){
        ballMoveTime += STEP_TIME;
        float ballMoveDist = flatMoveDist(ballSpeed, ballMoveTime, ballSlideAcc, ballRollAcc);
        Point ballPos;
        ballPos.x = ballPoint.x + ballMoveDist * cos(passLineDir);
        ballPos.y = ballPoint.y + ballMoveDist * sin(passLineDir);
        if(!isInField(ballPos) || ballMoveDist > passLineDist)
            return true;
        float adjustDir = atan2(mePoint.y - ballPos.y+1e-5, mePoint.x - ballPos.x+1e-5);
        Point testPoint;
        testPoint.x = ballPos.x + SAFE_DIST * cos(adjustDir);
        testPoint.y = ballPos.y + SAFE_DIST * sin(adjustDir);
        float enemyTime = predictedTime(mePoint.x, mePoint.y, testPoint.x, testPoint.y, meVel.x, meVel.y, true);
        theirTime = enemyTime;//记录最后的截球时间
        if(enemyTime + responseTime - ballMoveTime < 0)
            return false;
    }
}

#pragma acc routine seq
bool ACCCore::chipSecurityCheck(double & theirTime, Point mePoint, Point ballPoint, Point target, Vector meVel, Vector ballVel,
                                        int enemyRole, float responseTime,
                                        bool ignoreTheirGuard, bool isSim){
    float BALL_ACC = (isSim ? ROLLING_FRACTION_SIM : ROLLING_FRACTION_REAL) / 2.0;
    theirTime = 100;
    Point passLine;
    passLine.x = target.x - ballPoint.x;
    passLine.y = target.y - ballPoint.y;
    float passLineDist = sqrt(passLine.x * passLine.x + passLine.y * passLine.y) -PLAYER_SIZE_A;
    float passLineDir = atan2(passLine.y+1e-5, passLine.x+1e-5);

    float chipLength1 = sqrt(ballVel.x * ballVel.x + ballVel.y * ballVel.y) / 1000;
    float chipTime1 = sqrt(2.0 * chipLength1 * tan(CHIP_FIRST_ANGLE) / G);
    float chipLength2 = (CHIP_LENGTH_RATIO - 1) * chipLength1;
    float chipTime2 = sqrt(2 * chipLength2 * tan(CHIP_SECOND_ANGLE) / G);
    chipLength1 *= 1000;
    chipLength2 *= 1000;
    Point startPos;
    startPos.x = ballPoint.x + (chipLength1 + chipLength2) * cos(passLineDir);
    startPos.y = ballPoint.y + (chipLength1 + chipLength2) * sin(passLineDir);
    float startTime = chipTime1 + chipTime2;
    float startVel = pow(chipTime1 * 1000 * G / (2 * sin(CHIP_FIRST_ANGLE)), 2) * CHIP_VEL_RATIO / 9800;
    float startDist = Dist(startPos, ballPoint);
    // Point pedal = projectionPointToLine(ballPoint, target, mePoint);

    Point pedal;
    if (target.x == ballPoint.x) {
        pedal.x = ballPoint.x;
        pedal.y = mePoint.y;
    } else {
        // 如果该线段不平行于X轴也不平行于Y轴，则斜率存在且不为0。设线段的两端点为pt1和pt2，斜率为：
        float k = (target.y - ballPoint.y) / (target.x - ballPoint.x);
        // 该直线方程为:                  y = k* ( x - pt1.x) + pt1.y
        // 其垂线的斜率为 -1/k,垂线方程为:  y = (-1/k) * (x - point.x) + point.y
        // 联立两直线方程解得:
        pedal.x = (k * k * ballPoint.x + k * (mePoint.y - ballPoint.y) + mePoint.x) / (k * k + 1);
        pedal.y = k * (pedal.x - ballPoint.x) + ballPoint.y;
    }


    if(pedal.x > fmin(startPos.x,target.x) && pedal.x < fmax(startPos.x,target.x)){
        if(Dist(mePoint, pedal) < SAFE_DIST) return false;
    }
    else{
        if(fmin(Dist(mePoint,startPos),Dist(mePoint,target)) < SAFE_DIST) return false;
    }
    if(enemyRole == 2 && ignoreTheirGuard) return true;
    Point ballPos = startPos;
    float ballSpeed = startVel;
    float ballMoveTime = startTime;
    float ballMoveDist = startDist;
    while(1){
        ballMoveTime += STEP_TIME;
        ballSpeed = startVel - BALL_ACC * (ballMoveTime - startTime);
        if(ballSpeed < 0) ballSpeed = 0;
        ballMoveDist = startDist + (ballSpeed + startVel) / 2 * (ballMoveTime - startTime);
        ballPos.x = ballPoint.x + ballMoveDist * cos(passLineDir);    // if (chipFlag){
    //     ballChipSpeed = calculateChipVel(ballLineDist, catchtime + OUR_PREDICT_BUFFER_TIME, true);
    //     if(isOutOfLimit(ballChipSpeed, MAX_CHIP_VEL, MIN_CHIP_VEL, 0.05)){
    //         chipFlag = false;
    //     }
    // }
        ballPos.y = ballPoint.y + ballMoveDist * sin(passLineDir);
        if(!isInField(ballPos) || ballMoveDist > passLineDist)
            return true;
        float adjustDir = atan2(mePoint.y - ballPos.y+1e-5, mePoint.x - ballPos.x+1e-5);
        Point testPoint;
        testPoint.x = ballPos.x + SAFE_DIST * cos(adjustDir);
        testPoint.y = ballPos.y + SAFE_DIST * sin(adjustDir);
        float enemyTime = predictedTime(mePoint.x, mePoint.y, testPoint.x, testPoint.y, meVel.x, meVel.y, true);
        theirTime = enemyTime;//记录最后的截球时间
        if(enemyTime + responseTime - ballMoveTime < 0)
            return false;
    }

}

#pragma acc routine seq
void ACCCore::calcuInfo(Point &candidate, Point ballPos, float &catchtime,  Point playerPos, Vector playerVel, float & chipVel, float & flatVel){

    if(!isInField(candidate) || isInPenalty(candidate)){
        flatVel = -1;
        return;
    }    
    if(!isInField(ballPos) || isInPenalty(ballPos)){
        flatVel = -1;
        return;
    } 
    //截球时间
    catchtime = predictedTime(playerPos.x, playerPos.y, candidate.x, candidate.y, playerVel.x, playerVel.y, false);
    float ballLineDist = sqrt((candidate.x - ballPos.x) * (candidate.x - ballPos.x) + (candidate.y - ballPos.y) * (candidate.y - ballPos.y));
    float ballLineAngle = atan2(candidate.y - ballPos.y + 1e-5, candidate.x - ballPos.x + 1e-5);
    float ballFlatSpeed, ballChipSpeed;
    Vector ballFlatVel, ballChipVel;

    ballFlatSpeed = calculateFlatVel(ballLineDist, catchtime + OUR_PREDICT_BUFFER_TIME, true);
    if(isOutOfLimit(ballFlatSpeed, MAX_FLAT_VEL, MIN_FLAT_VEL, 0.05)){
        if(ballFlatSpeed > MAX_FLAT_VEL){
            ballFlatSpeed = MAX_FLAT_VEL;
            ballFlatVel.x = ballFlatSpeed * cos(ballLineAngle);
            ballFlatVel.y = ballFlatSpeed * sin(ballLineAngle);
            predictedFlatInterTime(playerPos, ballPos, playerVel,ballFlatVel,
                                        INITIAL_VALUE, &candidate, &catchtime, OUR_RESPONSE_TIME,false,true);
            double securityTime = 1000.0;
            if(!isInField(candidate) || isInPenalty(candidate)){
                flatVel = -1;
                return;
            }    
        }
    }


    // if (chipFlag){
    //     ballChipSpeed = calculateChipVel(ballLineDist, catchtime + OUR_PREDICT_BUFFER_TIME, true);
    //     if(isOutOfLimit(ballChipSpeed, MAX_CHIP_VEL, MIN_CHIP_VEL, 0.05)){
    //         chipFlag = false;
    //     }
    // }
    
    flatVel = ballFlatSpeed;
    // chipVel = ballChipSpeed;
}

#pragma acc routine seq
void ACCCore::checkSecurity(Point candidate, Point ballPos,bool &passFlag, bool &chipFlag, bool &flatFlag, Player enemy, float ballFlatSpeed, float ballChipSpeed){    
    
    if(!isInField(candidate) || isInPenalty(candidate)){
        passFlag = false;
        return;
    }    
    if(!isInField(ballPos) || isInPenalty(ballPos)){
        passFlag = false;
        return;
    } 
    
    float ballLineAngle = atan2(candidate.y - ballPos.y + 1e-5, candidate.x - ballPos.x + 1e-5);
    
    Vector ballFlatVel, ballChipVel;


    ballFlatVel.x = ballFlatSpeed * cos(ballLineAngle);
    ballFlatVel.y = ballFlatSpeed * sin(ballLineAngle);
    // ballChipVel.x = ballChipSpeed * cos(ballLineAngle);
    // ballChipVel.y = ballChipSpeed * sin(ballLineAngle);


    //判断敌人类型
    int enemyRole = 0;

    if(isInPenalty(enemy.Pos, 0))
        enemyRole = 1;

    else if(isInPenalty(enemy.Pos, 300))
        enemyRole = 2;
    
    //球线扫描
    double theirFlatTime, theirChipTime;
    flatFlag = flatSecurityCheck(theirFlatTime, enemy.Pos, ballPos,candidate, enemy.Vel,ballFlatVel, enemyRole,THEIR_RESPONSE_TIME,IGNORE_DIST,IGNORE_GOALIE,IGNORE_GUARD,true);
    //chipFlag = chipSecurityCheck(theirChipTime, enemies[k].Pos, ballPos,candidate,enemies[k].Vel,ballChipVel, enemyRole,THEIR_CHIP_RESPONSE_TIME,IGNORE_GUARD,true);

    if (!flatFlag) theirFlatTime = 0.01;
    // if (!chipFlag) theirChipTime = 0.01;

    if (!flatFlag && !chipFlag){
        passFlag = false;
    }

    return;
}


#pragma acc routine seq
float ACCCore::evaluatePassTwoCar(Point ballPoint, Point candidate1, Point candidate2, Player enemies[],Point trueLeaderPoint, Point _leaderPoint){
    
    Vector midToLeader, midToEnd, ballToLeader;

    // test for correctness of angele
    // leaderPoint.x = 1; leaderPoint.y = 1;
    // candidate1.x = 0; candidate1.y = 0;
    // candidate2.x = 0; candidate2.y = 1;

    midToLeader.x = _leaderPoint.x - candidate1.x;
    midToEnd.x = candidate2.x - candidate1.x;
    midToLeader.y = _leaderPoint.y - candidate1.y;
    midToEnd.y = candidate2.y - candidate1.y;
    // ballToLeader.x = _leaderPoint.x - ballPoint.x;
    // ballToLeader.y = _leaderPoint.y - ballPoint.y;
    ballToLeader.x = trueLeaderPoint.x - ballPoint.x;
    ballToLeader.y = trueLeaderPoint.y - ballPoint.y;

    //------两次传球需要有进步
    float leaderToCan2 = candidate2.x - _leaderPoint.x;

    //------leader附近需要有敌人----
    float closestToLeader = minEnermyDistToPoint(_leaderPoint, enemies);

    //------传球流畅度评分------
    //中间车 传球角度
    float passAngle = vectorAngle(midToLeader, midToEnd);

    // std::cout<<"angle: "<<passAngle<<std::endl;
    // leader 传球角度
    float turnAngle = vectorAngle(midToLeader, ballToLeader); 

    //中间车离leader的距离
    float distToLeader = vectorMod(midToLeader);
    float disBetweenTwo = vectorMod(midToEnd);

    // 不是越近越好
    if (distToLeader < 200 || disBetweenTwo < 200){
        return -1;
    }
    if (distToLeader < 500 || disBetweenTwo < 500){
        distToLeader = 20000;
    }

    //leader - candidate1 安全度
    float distToPassLine1 = minEnermyDistToPassLine(_leaderPoint, candidate1, enemies);
    float closestToP1 = minEnermyDistToPoint(candidate1, enemies);

    //candidate1 - candidate2 安全度

    float distToPassLine2 = minEnermyDistToPassLine(candidate1, candidate2, enemies);
    float closestToP2 = minEnermyDistToPoint(candidate2, enemies);

    //-----第二车的威胁度-------
    Point p0,p1,p2,p3;
    p0 = candidate2; 
    p1.x = PITCH_LENGTH_A / 2; p1.y = -GOAL_WIDTH_A / 2;
    p2.x = PITCH_LENGTH_A / 2; p2.y = GOAL_WIDTH_A / 2;
    p3.x = PITCH_LENGTH_A / 2; p3.y = 0;

    //计算有效射门角度 ，太复杂了不算


    //计算第二脚的折射角
    Vector v1; v1.x = candidate1.x - p0.x; v1.y = candidate1.y - p0.y;
    Vector v2; v2.x = p3.x - p0.x; v2.y = p3.y - p0.y;
    float refracAngle = vectorAngle(v1, v2);

    // 计算到球门的距离
    float defDist = Dist(p0, p3);


    //-----化解危机情况-----

    //归一化
    passAngle = passAngle>M_PI/18 ? (1 - passAngle/M_PI) : -1;
    turnAngle = 1 - turnAngle/M_PI;
    distToLeader = distToLeader > 6000 ? 0 : (1 - distToLeader / 6000);

    distToPassLine1 = distToPassLine1 > 750 ? 1 : distToPassLine1 / 750;
    distToPassLine2 = distToPassLine2 > 750 ? 1 : distToPassLine2 / 750;
    closestToP1 = closestToP1 > 300 ? 1 : (closestToP1 < 150 ? 0 : (closestToP1 - 150)/150);
    closestToP2 = closestToP2 > 300 ? 1 : (closestToP2 < 150 ? 0 : (closestToP2 - 150)/150);
    refracAngle = 1 - refracAngle/M_PI;
    defDist = 1 - defDist/PITCH_LENGTH_A;

    closestToLeader = closestToLeader<800 ? 1 : -1;
    leaderToCan2 = leaderToCan2 / PITCH_LENGTH_A;

    float score = 100 / PASS_PARAM_NEW::Wtotal * (PASS_PARAM_NEW::WpassAngle * passAngle +
                                                      PASS_PARAM_NEW::WturnAngle * turnAngle +
                                                      PASS_PARAM_NEW::Wdist * distToLeader + 
                                                      PASS_PARAM_NEW::WdistToPassLine1 * distToPassLine1 + 
                                                      PASS_PARAM_NEW::WclosestToP1 * closestToP1 + 
                                                      PASS_PARAM_NEW::WdistToPassLine2 * distToPassLine2 + 
                                                      PASS_PARAM_NEW::WclosestToP2 * closestToP2 + 
                                                      PASS_PARAM_NEW::Wrefrac * refracAngle + 
                                                      PASS_PARAM_NEW::Wdef * defDist + 
                                                      PASS_PARAM_NEW::WenemyToLeader * closestToLeader + 
                                                      PASS_PARAM_NEW::WmakeProgress * leaderToCan2);
    // std::cout<<" score: "<<score<<std::endl;

    return score;
}


void ACCCore::updateBestPass(){
    //本函数应该并行计算
    // TODO 建议把所有在场车做一个映射 而不是遍历0-15，减少GPU占用，还没实现
    int n = PLAYER_NUM_A; //一支队伍最大球员编号数量

    update_device();

    int car_num[PLAYER_NUM_A];
    int cnt = 0;
    for (int i=0; i<n; i++)
    {
        if (players_G[i].isValid){
            car_num[cnt] = i;
            cnt++;
        }
    }

    int ene_num[PLAYER_NUM_A];
    int cnt_e = 0;
    for (int i=0; i<n; i++)
    {
        if (enemies_G[i].isValid){
            ene_num[cnt_e] = i;
            cnt_e++;
        }
    }   
    //begin to calcu
    //优化采用分三块并行 代价是看似冗余的计算量 和 冗长的代码
    //-------calcu infos
    #pragma acc parallel num_gangs(256) num_workers (16) vector_length(32) present(players_G[0:16], enemies_G[0:16], _leader_G, _leaderPoint_G, trueLeaderPoint_G, _ballPoint_G, INFO[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM])
    {
        #pragma acc loop gang collapse(2) 
        for (int idx_1=0; idx_1<cnt; idx_1++)
            for (int idx_2=0; idx_2<cnt; idx_2++)
                #pragma acc loop worker //collapse(2)
                for (int angle_num2 = 0; angle_num2<MAX_ANGLE_NUM; angle_num2++)
                //for (int dist_num2 = BASE_DIST_NUM; dist_num2<MAX_DIST_NUM + BASE_DIST_NUM; dist_num2++){
                        #pragma acc loop vector collapse(2)  
                        for (int angle_num1 = 0; angle_num1<MAX_ANGLE_NUM; angle_num1++)
                            for (int dist_num1 = BASE_DIST_NUM; dist_num1<MAX_DIST_NUM + BASE_DIST_NUM; dist_num1++){
                            
                            int i = car_num[idx_1];
                            int j = car_num[idx_2];

                            if(i == _leader_G || j == _leader_G || i==j ){
                                continue;
                            }
                            
                            Point center1 = players_G[i].Pos;//两车撒点
                            Vector vel1 = players_G[i].Vel;
                            Point center2 = players_G[j].Pos;
                            Vector vel2 = players_G[j].Vel;                            

                            int dist_num2 = 3;//为减小复杂度 第二辆车只撒最外圈
                            float angle1 = (float) angle_num1 / MAX_ANGLE_NUM * M_2PI;//撒点离中心点角度
                            float dist1 = (float) dist_num1 * DIST_STEP;//撒点离中心点距离
                            float angle2 = (float) angle_num2 / MAX_ANGLE_NUM * M_2PI;//撒点离中心点角度
                            float dist2 = (float) dist_num2 * DIST_STEP;//撒点离中心点距离                            
                            
                            //候选点 目前只在receiver旁边撒点 怕算不过来
                            Point candidate1, candidate2;//当前撒的点对
                            candidate1.x = center1.x + dist1 * cos(angle1);
                            candidate1.y = center1.y + dist1 * sin(angle1);
                            candidate2.x = center2.x + dist2 * cos(angle2);
                            candidate2.y = center2.y + dist2 * sin(angle2);

                            //对两两点 连通性判断
                            bool passFlag = true;//用于判断对目标点安全性的标志位
                            bool chipFlag = false;//暂时不考虑挑球的传球
                            bool flatFlag = true;
                            float interTime1, interTime2;
                            float chipVel1, chipVel2, flatVel1, flatVel2;

                            calcuInfo(candidate1, _leaderPoint_G, interTime1, center1, vel1, chipVel1, flatVel1);
                            calcuInfo(candidate2, candidate1, interTime2, center2, vel2, chipVel2, flatVel2);
                            INFO[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0].flatTime1 = interTime1;
                            INFO[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0].flatTime2 = interTime2;
                            INFO[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0].flatVel1 = flatVel1;
                            INFO[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0].flatVel2 = flatVel2;
                        }
    }
    //-------calcu security
    #pragma acc parallel num_gangs(1024) num_workers (16) vector_length(32) present(players_G[0:16], enemies_G[0:16], _leader_G, _leaderPoint_G, trueLeaderPoint_G, _ballPoint_G, INFO[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM], RESULT[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM])
    {
        //i中间车、j接球车
        #pragma acc loop gang collapse(3) 
        for (int idx_1=0; idx_1<cnt; idx_1++)
            for (int idx_2=0; idx_2<cnt; idx_2++)
                for (int idx_3 = 0; idx_3<cnt_e; idx_3++)
                #pragma acc loop worker //collapse(2)
                for (int angle_num2 = 0; angle_num2<MAX_ANGLE_NUM; angle_num2++)
                //for (int dist_num2 = BASE_DIST_NUM; dist_num2<MAX_DIST_NUM + BASE_DIST_NUM; dist_num2++){
                        #pragma acc loop vector collapse(2)  
                        for (int angle_num1 = 0; angle_num1<MAX_ANGLE_NUM; angle_num1++)
                            for (int dist_num1 = BASE_DIST_NUM; dist_num1<MAX_DIST_NUM + BASE_DIST_NUM; dist_num1++){
                            
                            int i = car_num[idx_1];
                            int j = car_num[idx_2];
                            int k = ene_num[idx_3];

                            if(i == _leader_G || j == _leader_G || i==j ){
                                continue;
                            }
                            
                            Point center1 = players_G[i].Pos;//两车撒点
                            Vector vel1 = players_G[i].Vel;
                            Point center2 = players_G[j].Pos;
                            Vector vel2 = players_G[j].Vel;                            

                            int dist_num2 = 3;//为减小复杂度 第二辆车只撒最外圈
                            float angle1 = (float) angle_num1 / MAX_ANGLE_NUM * M_2PI;//撒点离中心点角度
                            float dist1 = (float) dist_num1 * DIST_STEP;//撒点离中心点距离
                            float angle2 = (float) angle_num2 / MAX_ANGLE_NUM * M_2PI;//撒点离中心点角度
                            float dist2 = (float) dist_num2 * DIST_STEP;//撒点离中心点距离                            
                            
                            //候选点 目前只在receiver旁边撒点 怕算不过来
                            Point candidate1, candidate2;//当前撒的点对
                            candidate1.x = center1.x + dist1 * cos(angle1);
                            candidate1.y = center1.y + dist1 * sin(angle1);
                            candidate2.x = center2.x + dist2 * cos(angle2);
                            candidate2.y = center2.y + dist2 * sin(angle2);

                            //对两两点 连通性判断
                            bool passFlag = true;//用于判断对目标点安全性的标志位
                            bool chipFlag = false;//暂时不考虑挑球的传球
                            bool flatFlag = true;
                            float interTime1, interTime2;

                            Player enemy = enemies_G[k];
                            
                            InfoType info = INFO[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0];
                            
                            checkSecurity(candidate1, _leaderPoint_G, passFlag, chipFlag, flatFlag, enemy, info.flatVel1, 0);
                            if (!passFlag){
                                ResultType r;
                                r.passable = false;
                                RESULT[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0][idx_3] = r;
                                continue;
                            }

                            passFlag = true; flatFlag = true; chipFlag = false;
                            checkSecurity(candidate2, candidate1, passFlag, chipFlag, flatFlag, enemy, info.flatVel2, 0);
                            
                            ResultType r;
                            r.passable = passFlag;
                            r.flatVel1 = info.flatVel1;
                            r.flatVel2 = info.flatVel2;
                            
                            RESULT[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0][idx_3] = r;

                    }
    }


    //---------calcu score


    #pragma acc parallel num_gangs(256) num_workers (16) vector_length(32) present(players_G[0:16], enemies_G[0:16], _leader_G, _leaderPoint_G, trueLeaderPoint_G, _ballPoint_G, RESULT[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM],SCORE[0:16][0:16][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM][0:MAX_ANGLE_NUM][0:MAX_DIST_NUM])
    {
        //begin to calcu
        //i中间车、j接球车
        #pragma acc loop gang collapse(2) 

        for (int idx_1=0; idx_1<cnt; idx_1++)
            for (int idx_2=0; idx_2<cnt; idx_2++)
                #pragma acc loop worker //collapse(2)
                for (int angle_num2 = 0; angle_num2<MAX_ANGLE_NUM; angle_num2++)
                //for (int dist_num2 = BASE_DIST_NUM; dist_num2<MAX_DIST_NUM + BASE_DIST_NUM; dist_num2++){
                        #pragma acc loop vector collapse(2)  
                        for (int angle_num1 = 0; angle_num1<MAX_ANGLE_NUM; angle_num1++)
                            for (int dist_num1 = BASE_DIST_NUM; dist_num1<MAX_DIST_NUM + BASE_DIST_NUM; dist_num1++){
                            
                            bool passable = true;

                            for (int k=0; k<cnt_e; k++){
                                if (!RESULT[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0][k].passable){
                                    passable = false;
                                    break;
                                }
                            }

                            
                            int i = car_num[idx_1];
                            int j = car_num[idx_2];

                            if(i == _leader_G || j == _leader_G || i==j || !passable){
                                ScoreType r;
                                r.passScore = -1;
                                SCORE[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0] = r;
                                continue;
                            }
                        
                            Point center1 = players_G[i].Pos;//两车撒点
                            Vector vel1 = players_G[i].Vel;
                            Point center2 = players_G[j].Pos;
                            Vector vel2 = players_G[j].Vel;                            

                            int dist_num2 = 3;//为减小复杂度 第二辆车只撒最外圈
                            float angle1 = (float) angle_num1 / MAX_ANGLE_NUM * M_2PI;//撒点离中心点角度
                            float dist1 = (float) dist_num1 * DIST_STEP;//撒点离中心点距离
                            float angle2 = (float) angle_num2 / MAX_ANGLE_NUM * M_2PI;//撒点离中心点角度
                            float dist2 = (float) dist_num2 * DIST_STEP;//撒点离中心点距离                            
                            
                            //候选点 目前只在receiver旁边撒点 怕算不过来
                            Point candidate1, candidate2;//当前撒的点对
                            candidate1.x = center1.x + dist1 * cos(angle1);
                            candidate1.y = center1.y + dist1 * sin(angle1);
                            candidate2.x = center2.x + dist2 * cos(angle2);
                            candidate2.y = center2.y + dist2 * sin(angle2);


                            //对两两点 评分
                            float passScore = evaluatePassTwoCar(_ballPoint_G, candidate1, candidate2, enemies_G, trueLeaderPoint_G, _leaderPoint_G);

                            ScoreType r;
                            r.passScore = passScore;
                            r.flatVel1 = RESULT[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0][0].flatVel1;//冗余了 随便取一个
                            r.flatVel2 = RESULT[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0][0].flatVel2;
                            r.p1 = candidate1;
                            r.p2 = candidate2;

                            SCORE[idx_1][idx_2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0] = r;
                    }
    }
    update_host();

    //草 怎么锁啊 只能存下来
    bestFlatPass2Q = 10;
    PAIR_EXIST = false;

    for (int idx1=0; idx1<cnt; idx1++)
    for (int idx2=0; idx2<cnt; idx2++)
        for (int angle_num1 = 0; angle_num1<MAX_ANGLE_NUM; angle_num1++)
        for (int dist_num1 = BASE_DIST_NUM; dist_num1<MAX_DIST_NUM + BASE_DIST_NUM; dist_num1++)
            for (int angle_num2 = 0; angle_num2<MAX_ANGLE_NUM; angle_num2++)
            {
                int i = car_num[idx1];
                int j = car_num[idx2];
                ScoreType r = SCORE[idx1][idx2][angle_num1][dist_num1 - BASE_DIST_NUM][angle_num2][0];
                if (r.passScore > bestFlatPass2Q) {
                    PAIR_EXIST = true;
                    bestFlatPass2Q = r.passScore;
                    bestFlatMidPos = r.p1;
                    bestFlatEndPos = r.p2;
                    bestFlatMidNum = i;
                    bestFlatEndNum = j;
                    //vel pass to mid
                    bestFlatMidVel = r.flatVel1;
                    //vel pass to end
                    bestFlatEndVel = r.flatVel2;
                }
            }                
}
