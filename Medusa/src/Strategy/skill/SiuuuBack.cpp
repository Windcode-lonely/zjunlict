#include "SiuuuBack.h"
#include "GuardPosV2.h"
#include "GuardPosV3.h"
#include "skill/Factory.h"
#include "SkillUtils.h"
#include "KickStatus.h"
#include "TaskMediator.h"
#include "CircleMotionV2.h"
#include "Global.h"
#include <GDebugEngine.h>

namespace {
    const double BUFFER = PARAM::Field::BALL_SIZE+PARAM::Vehicle::V2::PLAYER_SIZE*0.5;
    CGeoPoint PENALTY_RIGHT_UP(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH+BUFFER, PARAM::Field::PENALTY_AREA_WIDTH/2+BUFFER);
    CGeoPoint PENALTY_RIGHT_DOWN(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH+BUFFER, -PARAM::Field::PENALTY_AREA_WIDTH/2-BUFFER);
    CGeoPoint PENALTY_LEFT_UP(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2+BUFFER);
    CGeoPoint PENALTY_LEFT_DOWN(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PENALTY_AREA_WIDTH/2-BUFFER);

    const int too_left_shift = 1000;
    const int too_mid_shift = 400;
    const int too_right_shift = 1300;
    const int too_close_shift = 500;
    std::array<std::string, PARAM::Field::MAX_PLAYER> lastTask = {};
}

SiuuuBack::SiuuuBack()
{
}

void SiuuuBack::plan(const CVisionModule* pVision) {
    int player = task().executor;
    int guardNum = task().player.kick_flag;
    bool defendzzx = messinew->getdefendzzx();
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(player);
    int bestenemy = ZSkillUtils::instance()->getTheirBestPlayer();
    int holdenemy = ZSkillUtils::instance()->getTheirHoldingPlayer();
    CGeoPoint shootPos = ball.Valid() ? ball.Pos() : holdenemy == -1 ? pVision->theirPlayer(bestenemy).Pos() : pVision->theirPlayer(holdenemy).Pos();
    if(!Utils::IsInField(shootPos)) shootPos = CGeoPoint(0, 0);
    // bool is_ball_in_penalty = PENALTY_LEFT_UP.x()<shootPos.x() && shootPos.x()<PENALTY_RIGHT_UP.x() && PENALTY_LEFT_UP.y()>shootPos.y() && shootPos.y()>PENALTY_LEFT_DOWN.y();
    double alert_thres = 0.0;
    bool is_ball_in_penalty = Utils::InOurPenaltyArea(shootPos, alert_thres); // 3.27, mly

    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
    CGeoPoint ballLineProjection = ballLine.projection(me.RawPos());
    CVector pro2me = me.RawPos() - ballLineProjection;
    CVector ball2me = me.RawPos() - ball.Pos();
    bool force_stop = false;
    if (is_ball_in_penalty && pro2me.mod() < PARAM::Vehicle::V2::PLAYER_SIZE && fabs(Utils::Normalize(ball2me.dir() - ball.Vel().dir())) < PARAM::Math::PI / 2) { 
        force_stop = true;
    }

    GDebugEngine::Instance()->gui_debug_msg(
        CGeoPoint(-2500, 2000-player*200), 
        QString("(BACK:%1)%2%3%4%5")
            .arg(player)
            .arg(force_stop ? 1 : 0)
            .arg(is_ball_in_penalty ? 1 : 0)
            .arg((pro2me.mod() < PARAM::Vehicle::V2::PLAYER_SIZE) ? 1 : 0)
            .arg((fabs(Utils::Normalize(ball2me.dir() - ball.Vel().dir())) < PARAM::Math::PI / 2) ? 1 : 0)
            .toLatin1(), 
        COLOR_YELLOW
    );

    TaskT GuardTask(task());
    GuardPosV2::Instance()->updateVision(pVision, guardNum);
    GuardPosV3::Instance()->updateVision(pVision, guardNum);
    CGeoPoint targetPos;
    if(defendzzx) {
        targetPos = GuardPosV3::Instance()->backPosVec(player);
    }
    else {
        targetPos = GuardPosV2::Instance()->backPosVec(player);
    }
    if(!Utils::InOurPenaltyArea(me.Pos(), 1000)) GuardTask.player.flag |= PlayerStatus::ALLOW_DSS;
//    TaskMediator::Instance()->setRoleInLua(player, "back");

    GuardTask.player.angle = !is_ball_in_penalty? (shootPos - me.Pos()).dir() : (me.Pos() - shootPos).dir() ;
    // GuardTask.player.angle = !is_ball_in_penalty? (shootPos - me.Pos()).dir() : 0;
    // GuardTask.player.angle = (shootPos - me.Pos()).dir();
    GuardTask.player.pos = targetPos;
    GuardTask.player.flag |= PlayerStatus::USE_DIR; // 使用角度PID
    double dirgoal = atan2(me.Pos().y(), me.Pos().x()+4500); 
    if(me.RawDir()<M_PI/3.0 && me.RawDir()>-M_PI/3.0)
        KickStatus::Instance()->setChipKick(player, 2700);
    else if(me.RawDir()<(dirgoal+M_PI/6.0) && me.RawDir()>(dirgoal-M_PI/6.0))
        KickStatus::Instance()->setKick(player, 800);

    if(guardNum == 2){
        if(me.Pos().dist(targetPos) > PARAM::Vehicle::V2::PLAYER_SIZE * 4 && Utils::InOurPenaltyArea(me.Pos(), 500) && holdenemy == -1) {
            if(abs(me.Pos().y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2.0) {
                // GuardTask.player.vel = CVector(0, fmin(ball.VelY()*0.5, 1000));
                GuardTask.player.vel = CVector(fmin(ball.VelX()*2, 5000), fmin(ball.VelY()*2, 5000));
            }
        }
    }

    if(force_stop){
        GuardTask.player.pos = ballLineProjection;
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
        // setSubTask(TaskFactoryV2::Instance()->StopRobot(GuardTask));
    }
    else{
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
    }
    
    bool safe4back2getball = true;
    double check_dist_thres = 500;

    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) { // 如果本车周边一定距离内有非己方后卫，那么后卫不负责拿球
        if (i == player) continue;
        const PlayerVisionT& other = pVision->ourPlayer(i);
        if (other.Valid()) {
            if (!TaskMediator::Instance()->isBack(i) && me.Pos().dist(other.Pos()) < check_dist_thres) {
                safe4back2getball = false;
                break;
            }
        }
    }

    if (safe4back2getball) {
        for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
            const PlayerVisionT& enemy = pVision->theirPlayer(i);
            if (enemy.Valid()) {
                if (me.Pos().dist(enemy.Pos()) < check_dist_thres) {
                    safe4back2getball = false;
                    break;
                }
            }
        }
    }
    
    double getball_thres = 300; // mly, 26.3.31 后卫主动拿球
    if(safe4back2getball && ball.Vel().mod() < 100 && me.Pos().dist(shootPos) < PARAM::Vehicle::V2::PLAYER_SIZE + getball_thres && !Utils::InOurPenaltyArea(shootPos, PARAM::Vehicle::V2::PLAYER_SIZE)) { // mly, 26.3.31
            int closestBack = -1;
            double minDist = 1e9;

            for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
                if(pVision->ourPlayer(i).Valid() && TaskMediator::Instance()->isBack(i)) {
                    double dist = pVision->ourPlayer(i).Pos().dist(ball.Pos());
                    if(dist < minDist) {
                        minDist = dist;
                        closestBack = i;
                    }
                }
            }

            if(closestBack == player) {
                // if(messinew->getLeaderNum()) {
                //     CGeoPoint leaderPos = messinew->getLeaderPos();
                //     GuardTask.player.angle = (leaderPos - me.Pos()).dir();
                // }
                GuardTask.player.pos = ball.Pos();
                setSubTask(TaskFactoryV2::Instance()->GetBallV4(GuardTask));
            }
    }


    CStatedTask::plan(pVision);
}

CPlayerCommand* SiuuuBack::execute(const CVisionModule *pVision)
{
    if(subTask()) return subTask()->execute(pVision);
    return nullptr;
}