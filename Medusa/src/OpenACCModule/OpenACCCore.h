/**************************************
* OpenACC acceleration core
* Author: Chen Yeke
* Created Date: 2022/9/22
**************************************/

#ifndef __OPENACC_CORE_H__
#define __OPENACC_CORE_H__

#include "singleton.hpp"
#include <cmath>
#include <MultiThread.h>
//--外参---
//场地参数
#define PENALTY_LENGTH_A 1000.0
#define PENALTY_WIDTH_A 2000.0
#define PLAYER_SIZE_A 90.0
#define PITCH_LENGTH_A 9000.0
#define PITCH_WIDTH_A 6000.0
#define GOAL_WIDTH_A 1000.0
#define GOAL_DEPTH_A 200.0
#define MAX_PLAYER_A 16//最大球员数量
#define PLAYER_NUM_A 16

#ifndef M_PI
#define M_PI 3.141592654
#endif
#define M_2PI 6.283185308
#define FIELD_BUFFER 300.0
#define PENALTY_BUFFER 200.0
//摩擦参数
#define ROLLING_FRACTION_REAL 800
#define ROLLING_FRACTION_SIM 1520
#define SLIDING_FRACTION_REAL (ROLLING_FRACTION_REAL * 15.0)
#define SLIDING_FRACTION_SIM (ROLLING_FRACTION_SIM * 15.0)
#define FLAT_ROLL_RATIO (5.0/7.0)
#define FLAT_SLIDE_RATIO (2.0/7.0)
//车球参数
#define PLAYER_CENTER_TO_BALL_CENTER 60
#define STEP_TIME 0.2
#define AVOID_DIST (2*PLAYER_SIZE_A)
#define SAFE_DIST (3.9*PLAYER_SIZE_A)
//---内参---
//撒点参数
#define MAX_ANGLE_NUM 8
#define MAX_DIST_NUM 3

#define DIST_STEP 350
#define BASE_DIST_NUM 1


//时间预测的运动学参数
#define OUR_MAX_SPEED (3000)
#define OUR_MAX_ACC (4500)
#define OUR_MAX_DEC (4500)

#define THEIR_MAX_SPEED (3000)
#define THEIR_MAX_ACC (4500)
#define THEIR_MAX_DEC (4500)

#define OUR_PREDICT_BUFFER_TIME (0.0)
#define THEIR_PREDICT_BUFFER_TIME (0.5)

#define MAX_FLAT_VEL (5000.0)
#define MIN_FLAT_VEL (2000.0)
#define MAX_CHIP_VEL (4000.0)
#define MIN_CHIP_VEL (500.0)

// 挑球模型参数
#define CHIP_FIRST_ANGLE (54.29 / 180.0 * M_PI)
#define CHIP_SECOND_ANGLE (45.59 / 180.0 * M_PI)
#define CHIP_VEL_RATIO  (0.6372)
#define MIN_CHIP_DIST (0.5)
#define MAX_CHIP_DIST (4.0)
#define MAX_CHIP_SPEED (50.0 * sqrt(2*G*MAX_CHIP_DIST/sin(2*CHIP_FIRST_ANGLE)))
#define MIN_CHIP_SPEED (50.0 * sqrt(2*G*MIN_CHIP_DIST/sin(2*CHIP_FIRST_ANGLE)))
#define CHIP_SPEED_UNIT ((MAX_CHIP_SPEED - MIN_CHIP_SPEED) / BLOCK_X_PASS)
#define CHIP_DIST_RATIO (0.8)
#define CHIP_LENGTH_RATIO (1.266)
//其他
#define INITIAL_VALUE (99999)

#define FRAME_PERIOD (1 / 75.0)
#define ZERO_NUM (1e-8)
#define A_FACTOR (1.5)
#define G (9.8)
#define SQRT_2 (1.414)

#define THREAD_NUM_PASS (128)
#define BLOCK_X_PASS (16)
#define BLOCK_Y_PASS (MAX_PLAYER * 2)
#define MAX_BALL_SPEED (6500)
#define MIN_BALL_SPEED (1000)
#define BALL_SPEED_UNIT ((MAX_BALL_SPEED - MIN_BALL_SPEED) / BLOCK_X_PASS)

#define MIN_DELTA_TIME (0)
#define OUR_RESPONSE_TIME (0.0)
#define CAN_NOT_GET_STOP_BALL (true)
#define STATIC_MODE (false)
#define SELFPASS_RESPONSE_TIME (0.2)

#define IGNORE_DIST (4*PLAYER_SIZE_A)
#define IGNORE_GOALIE (1)
#define IGNORE_GUARD (1)
#define THEIR_RESPONSE_TIME 0.0
#define THEIR_CHIP_RESPONSE_TIME 0.0
//传球角度误差, 角度制
#define PASS_ANGLE_ERROR 4

//摩擦系数
#define ROLLING_FRICTION 40
#define SLIDING_FRICTION 600

typedef struct {
            float x;
            float y;
        } Point;
    
class ACCCore{
    public:
        // 理论上只有这些暴露
        ACCCore();
        ~ACCCore();
        bool passPossible(int shooter, int receiver);
        void updateBestPass();
        void updateInfo();
        void uselessFun();
        // 下面都是能力不行暴露的
        //一些参数
        bool SELF_PASS;
        bool show_heatmap;
        bool show_shoot_pos;
        bool show_other_pos_score ;
        bool show_other_pos_score_2 ;
        bool show_free_kick_pos ;
        bool show_pass_points;
        bool show_pass_lines ;
        bool show_run_pos ;
        bool show_result_info ;
        bool show_selfpass_debug ;
        bool show_selfpass_points;
        int showWeightNum;
        bool IS_SIMULATION;
        bool FREE_KICK_DEBUG ;
        bool IGNORE_THEIR_GUARD;
        bool saveData ;
                
        double close_thread;
        double far_thread;

        

        typedef struct {
            Point a, b;
        }Pair;

        typedef struct {
            float x, y;
        } Vector;

        typedef struct {
            Point Pos;
            Vector Vel;
            bool isValid;
        } Player;

        typedef struct {
            Point bestShootPos;
            Point bestReceivePos;
            bool isValid;
            int shootMode;
            double len;
        } Edge;
        
        //运算用到的变量 暴露出来了
        Player players[MAX_PLAYER_A+1];//我方车和敌方车的位置速度信息
        Player enemies[MAX_PLAYER_A+1];
        int _leader;
        int _receiver;
        Point _leaderPoint;
        Point trueLeaderPoint;
        Point _ballPoint;
        Vector ballVelocity;
        float bestFlatPass2Q, bestFlatMidVel, bestFlatEndVel;
        Point bestFlatMidPos, bestFlatEndPos;
        int bestFlatMidNum, bestFlatEndNum;
        bool PAIR_EXIST;
        // std::vector<Pair> Pairs;
        // std::vector<Point> Pedals;
        void checkSecurity(Point candidate, Point ballPos,bool &passFlag, bool &chipFlag, bool &flatFlag, 
                           Player enemy, float ballFlatSpeed, float ballChipSpeed);
        void calcuInfo(Point &candidate, Point ballPos, float &catchtime, Point playerPos, Vector playerVel, float & chipVel, float & flatVel);
        float evaluatePassTwoCar(Point ballPoint, Point candidateFirst, Point candidateSecond, Player enemies[], Point trueLeaderPoint, Point _leaderPoint);
        void init_data();
        void exit_data();

        
    // private:
        Edge edges[MAX_PLAYER_A][MAX_PLAYER_A];//两个队员之间的动态连通性
        bool isInPenalty(Point p, float buffer=300);
        bool isInField(Point p, float buffer=500);
        bool isInEnemy(Point p1, Point p2, float buffer);
        bool isOutOfLimit(const float value, const float upLimit, const float lowLimit, const float range);
        float vectorMod(Vector v);
        float vectorMulti(Vector v1, Vector v2);
        float vectorAngle(Vector v1, Vector v2);
        float Dist(Point p1,Point p2);
        void compute_motion_1d(float x0, float v0, float v1, float a_max, float d_max,
                                       float v_max, float a_factor, float &traj_time);
        void compute_motion_1d_copy(float x0, float v0, float v1, float a_max, float d_max,
                                       float v_max, float a_factor, float &traj_time);
        float predictedTime(float x0, float y0, float x1, float y1, float vx, float vy, bool isTheir);
        bool predictedFlatInterTime(Point mePoint, Point ballPoint, Vector meVel, Vector ballVel,
                                            const float ballArriveTime, Point* interceptPoint, float* interTime,
                                            float responseTime, bool isTheir, bool isSim);
        bool flatSecurityCheck(double & theirTime, Point mePoint, Point ballPoint, Point target, Vector meVel, Vector ballVel,
                                       int enemyRole, float responseTime,
                                       float ignoreCloseEnemyDist, bool ignoreTheirGoalie, bool ignoreTheirGuard,
                                       bool isSim);
        bool predictedChipInterTime(Point mePoint, Point ballPoint, Vector meVel, Vector ballVel,
                                            const float ballArriveTime, Point* interceptPoint, float* interTime,
                                            float responseTime, bool isTheir, bool isSim);
        bool chipSecurityCheck(double & theirTime, Point mePoint, Point ballPoint, Point target, Vector meVel, Vector ballVel,
                                        int enemyRole, float responseTime,
                                        bool ignoreTheirGuard, bool isSim);

        float flatStopTime(const float startVel, const float slideAcc, const float rollAcc);
        float flatSlideTime(const float startVel, const float slideAcc);
        float flatRollTime(const float startVel, const float rollAcc);
        float flatRollDist(const float startVel, const float rollAcc);
        float flatSlideDist(const float startVel, const float slideAcc);
        float flatMoveDist(const float startVel, const float time, const float slideAcc, const float rollAcc);
        // Point projectionPointToLine(Point LP1, Point LP2, Point P);
        float calculateFlatVel(float distance, float interTime, bool isSim);
        float calculateChipVel(float distance, float interTime, bool isSim);
        
        float minEnermyDistToPassLine(Point point1, Point point2, Player enemies[]);
        float minEnermyDistToPoint(Point point, Player enemies[]);
        float enemyDistToLine(Point point1, Point point2, Point enemyPos);
        float vectorDir(Vector v);
        void update_host();
        void update_device();
};

typedef Singleton<ACCCore> ZACCCore;
#endif //__OPENACC_CORE_H__