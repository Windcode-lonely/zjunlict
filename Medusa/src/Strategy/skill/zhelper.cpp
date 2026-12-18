#include "zhelper.h"
#include <skill/Factory.h>
#include "VisionModule.h"
#include "utils.h"
#include "geometry.h"
#include "defence/DefenceInfo.h"
#include "SkillUtils.h"
#include "TaskMediator.h"
#include <RobotSensor.h>

CZHelper::CZHelper(){
    ZSS::ZParamManager::instance()->loadParam(DIR_REVERT,"ZHelper",false);
    _lastCycle = 0;
}

void CZHelper::plan(const CVisionModule* pVision){
    if ( pVision->getCycle() - _lastCycle > PARAM::Vision::FRAME_RATE * 0.1 ){
        setState(BEGINNING);
    }
    const MobileVisionT& ball = pVision->ball();
    int vecNumber = task().executor;   //我方小车
    // int enemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    int enemyNum = task().ball.Sender; // 支持指定车号
    if (enemyNum < 0 || !pVision->theirPlayer(enemyNum).Valid()) {
        enemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    }

    const PlayerVisionT& me = pVision->ourPlayer(vecNumber);
    const PlayerVisionT& enemy = pVision->theirPlayer(enemyNum);
    CGeoPoint enemyPos = enemy.Pos();
    CGeoPoint mePos = me.Pos();
    const CVector me2ball = ball.RawPos() - me.RawPos();
    const CVector me2enemy = enemy.RawPos() - me.RawPos();
    const auto enemy2me = me.RawPos() - enemy.RawPos();
    const auto ballPos = ball.Valid() ? ball.RawPos() : ball.Pos();
    const auto enemy2ball = enemy.RawPos() - ballPos;
    const auto ball2enemy = ballPos - enemy.RawPos();

    const auto defTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH/2,0);
    const auto enemy2deftarget = defTarget - enemy.RawPos();
    const auto me2deftarget = defTarget - me.RawPos();
    double theta_1 = Utils::Normalize(enemy.Vel().dir() - enemy2deftarget.dir());
    double enemyVn = enemy.Vel().mod()*sin(theta_1);
    double enemyVt = enemy.Vel().mod()*cos(theta_1);

    double meVn = enemyVn * me2deftarget.mod() / enemy2deftarget.mod();
    double meVt = enemyVt * me2deftarget.mod() / enemy2deftarget.mod();

    double theta_2 = atan2(meVn, meVt);
    double meVelDir = Utils::Normalize(theta_2 + me2deftarget.dir());
    double meVelMod = 200*10;//sqrt(meVn*meVn + meVt*meVt);
    if(enemy.Vel().mod() <  50*10) meVelMod = 0;


    auto target = enemyPos+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE*1.4,meVelDir);
//    auto smartTarget = enemyPos + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE*2,enemy2me.dir());
    auto smartTarget = enemyPos + Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_SIZE*2,meVelDir);
    if(Utils::InOurPenaltyArea(target + Utils::Polar2Vector(meVelMod/3, meVelDir), PARAM::Vehicle::V2::PLAYER_SIZE) || Utils::InTheirPenaltyArea(target + Utils::Polar2Vector(meVelMod/3, meVelDir), PARAM::Vehicle::V2::PLAYER_SIZE)) meVelMod = 0;
    auto vel = Utils::Polar2Vector(meVelMod, meVelDir);

    if (enemy2ball.mod()>PARAM::Vehicle::V2::PLAYER_SIZE*1.5){
        setSubTask(PlayerRole::makeItAMarkEnemy(vecNumber, enemyNum, ballPos)); //zblocking
        GDebugEngine::Instance()->gui_debug_msg(me.Pos(),"H:Blocking");
    }else{
        int flag = 0;
        if(me.Vel().mod()<1300){
            setSubTask(PlayerRole::makeItSimpleGoto(vecNumber, target, me2enemy.dir(), vel, 0, flag));
//            setSubTask(PlayerRole::makeItSimpleGoto(vecNumber, target, me2enemy.dir(), flag));
            GDebugEngine::Instance()->gui_debug_msg(me.Pos(),"H:Simple");
        }else{
//            int flag = PlayerStatus::NOT_AVOID_THEIR_VEHICLE;
//            setSubTask(PlayerRole::makeItGoto(vecNumber, smartTarget, me2enemy.dir(), vel, 0, flag));
            setSubTask(PlayerRole::makeItGoto(vecNumber, smartTarget, me2enemy.dir(), flag));
            GDebugEngine::Instance()->gui_debug_msg(me.Pos(),"H:Smart");
        }
    }
    _lastCycle = pVision->getCycle();
    CStatedTask::plan(pVision);
}

CPlayerCommand* CZHelper::execute(const CVisionModule* pVision){
    if( subTask() ) return subTask()->execute(pVision);
    return nullptr;
}
