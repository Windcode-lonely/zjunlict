#include "RobotPredictor.h"
#include <utils.h>
#include "RobotsCollision.h"
#include <string.h>
#include "parammanager.h"
#include "logger.h"

using namespace std;
namespace {
bool USE_IMU;
}
////const int MAX_ROBOT_LOST_TIME = int(0.5 * PARAM::Vision::FRAME_RATE + 0.5);

////// 由于图像的一次事故，帧率和系统延时改变了
////const double TOTAL_MOV_LATED_FRAME = 4.2f; //平移的延时(原来为5.4)
////const int NUM_MOV_LATENCY_FRAMES = static_cast<int>(TOTAL_MOV_LATED_FRAME);
////const float MOV_LATENCY_FRACTION  = TOTAL_MOV_LATED_FRAME - static_cast<float>(NUM_MOV_LATENCY_FRAMES);

////const double TOTAL_ROT_LATED_FRAME = 3.5f;//1.5f; // 转动的延时(原来为4.0)
////const int NUM_ROT_LATENCY_FRAMES = static_cast<int>(TOTAL_ROT_LATED_FRAME);
////const float ROT_LATENCY_FRACTION  = TOTAL_ROT_LATED_FRAME - static_cast<float>(NUM_ROT_LATENCY_FRAMES);

////const float MAX_SPEED = 500;
////const float ZERRO_SPEED = 8;

////double beta = 0.6;
//}
CRobotPredictor::CRobotPredictor() : _robotLostTime(0), _isHasRotation(true) {
    ZSS::ZParamManager::instance()->loadParam(USE_IMU, "IMU/useIMU", false);
//    _robotFilter.initialize(PARAM::File::RobotPosFilterDir + "slowMatrices.txt", PARAM::File::RobotPosFilterDir + "fastMatrices.txt");
//    _robotRotationFilter.initialize(PARAM::File::RobotRotFilterDir + "slowMatrices.txt", PARAM::File::RobotRotFilterDir + "fastMatrices.txt");
}

CRobotPredictor::CRobotPredictor(bool isHasRotation) : _robotLostTime(0), _isHasRotation(isHasRotation) {
    ZSS::ZParamManager::instance()->loadParam(USE_IMU, "IMU/useIMU", false);
    // _isHasRotation将在visionModule的构造函数里被设定, 并针对其值构造具有(或不具有)朝向的对手的CRobotPredictor对象
//    if (_isHasRotation) {
//        _robotFilter.initialize(PARAM::File::RobotPosFilterDir + "slowMatrices.txt", PARAM::File::RobotPosFilterDir + "fastMatrices.txt");
//        _robotRotationFilter.initialize(PARAM::File::RobotRotFilterDir + "slowMatrices.txt", PARAM::File::RobotRotFilterDir + "fastMatrices.txt");
//    } else {
//        _robotFilter.initialize(PARAM::File::RobotPosFilterDir + "slowMatrices.txt", PARAM::File::RobotPosFilterDir + "fastMatrices.txt");
//    }
}
void CRobotPredictor::updateVision(int cycle, const VehicleInfoT& player, const MobileVisionT& ball, bool invert) {
    // !!!!这里好像有问题:
    // 如果是对手车也能识别朝向,就会调用updateOurVision, 但因为在该函数里取不到cmd(只有我方车才有cmd存下来), 结果就不对.
    // 这里需要一个辨别我方车与对方车的方式!!
    RobotVisionData& predictedVision = _visionLogger.getVision(cycle);
    const double x = invert ? -player.pos.x : player.pos.x;
    const double y = invert ? -player.pos.y : player.pos.y;
    const double raw_x = invert ? -player.rawPos.x : player.rawPos.x;
    const double raw_y = invert ? -player.rawPos.y : player.rawPos.y;
    const double vel_x = invert ? -player.vel.x() : player.vel.x();
    const double vel_y = invert ? -player.vel.y() : player.vel.y();
    const double raw_vel_x = invert ? -player.raw_vel.x() : player.raw_vel.x();
    const double raw_vel_y = invert ? -player.raw_vel.y() : player.raw_vel.y();
    const double raw_vel_unfiltered_x = invert ? -player.raw_vel_unfiltered.x() : player.raw_vel_unfiltered.x();
    const double raw_vel_unfiltered_y = invert ? -player.raw_vel_unfiltered.y() : player.raw_vel_unfiltered.y();
    const double acc_x = invert ? -player.accelerate.x() : player.accelerate.x();
    const double acc_y = invert ? -player.accelerate.y() : player.accelerate.y();
    //std::cout << "Id:" << realNum << "\tPos: " << x << "," << y << "\tVel:" << player.vel
    //         << "\tdir:" << player.dir << std::endl;
    double dir, rawdir, dirVel, rawDirVel;

    dir = invert ? Utils::Normalize(player.dir + PARAM::Math::PI) : Utils::Normalize(player.dir);
    rawdir = invert ? Utils::Normalize(player.rawdir + PARAM::Math::PI) : Utils::Normalize(player.rawdir);

    dirVel = player.dirvel;//invert ? -player.dirvel : player.dirvel;
    rawDirVel = player.raw_dirVel;//invert ? -player.raw_dirVel : player.raw_dirVel;
    _collisionSimulator.reset(ball.RawPos(), ball.Vel()); // 初始化球的信息(对手没有朝向信息)

    predictedVision.cycle = cycle;
    predictedVision.SetRawPos(raw_x, raw_y);
    predictedVision.SetPos(x, y);
    predictedVision.SetDir(dir);
    predictedVision.SetRawDir(rawdir);
    predictedVision.SetValid(player.pos.valid);
    predictedVision.SetAcc(CVector(acc_x, acc_y));
    predictedVision.SetRawVel(CVector(raw_vel_x, raw_vel_y));
    predictedVision.SetRawVelUnfiltered(CVector(raw_vel_unfiltered_x, raw_vel_unfiltered_y));
    predictedVision.SetRawRotVel(rawDirVel);
    predictedVision.SetImuDir(player.imu_dir);
    predictedVision.SetImuRotateVel(player.imu_rotate_vel);
    predictedVision.SetImuDirBias(player.imu_bias);

    if (_isHasRotation) {//our robot
        if(_commandLogger.commandValid(cycle - 1))
            cmd = _commandLogger.getCommand(cycle - 1);
        else {
            auto tempcmd = _commandLogger.getCommand(cycle - 1);
            // if (player.pos.valid) LoggerWithBuffer::instance()->log(
            //     QString("!!!!!in cycle %1, get vel %2, %3")
            //     .arg(cycle - 1).arg(tempcmd.vel.x()).arg(tempcmd.vel.y())
            // );
            cmd.rot_speed = 0;
            cmd.vel = CVector(0, 0);
            if(player.pos.valid){
                if(_commandLogger.commandValid(cycle - 2)){
                    cmd = _commandLogger.getCommand(cycle - 2);
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000,2200),QString("use PAST CYCLE, now cycle: %1").arg(cycle).toLatin1(), COLOR_GREEN);
                }
                else{
                    auto tempcmd = _commandLogger.getCommand(cycle - 2);
                    // LoggerWithBuffer::instance()->log(
                    //     QString("!!!!!in cycle %1, get vel %2, %3")
                    //     .arg(cycle - 2).arg(tempcmd.vel.x()).arg(tempcmd.vel.y()
                    //     )
                    // );
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000,2000),"player vel is set to ZERO!!!", COLOR_GREEN);
                }
            }
        }
        // 用前一帧的命令当做当前的速度(考虑图像实际测得的速度!!! 实验结果表明: 考虑图像速度后整体会慢下来,效果不好)
        CVector updateVel = cmd.vel.rotate(_visionLogger.getVision(cycle - 1).Dir()) * 1;
        predictedVision.SetVel(updateVel);
        // modified by zhyaic 2014.3.26, 此处不能用下发的旋转速度做为此时机器人的旋转速度，尤其是当机器人在y方向有较大分量时
        // 这个地方应引起注意!!!!!!
        // modified by chenzhike 2020.11.1 用了imu之后把转速设置为转角所以不能简单赋值 需要改动command设置下发，所以先把图像的转速设置为状态, 改动：下发command需要知道是否use_dir
        if(USE_IMU && cmd.use_dir ) {
            predictedVision.SetRotVel(dirVel);
        }
        else predictedVision.SetRotVel(cmd.rot_speed); // 线性滤波
//        predictedVision.SetRotVel(rawDirVel);
    } else {
        predictedVision.SetVel(CVector(vel_x, vel_y));
        predictedVision.SetRotVel(dirVel);
    }
}

bool CRobotPredictor::checkValid(int cycle, const CGeoPoint & pos) {
    // 通过和上一帧的位置来比较,来确定当前以为的小车位置pos是否有效
    const double PLAYER_OUT_BUFFER = PARAM::Rule::Version == 2003 ? -20 : -50;
    if( !Utils::IsInField(pos, PLAYER_OUT_BUFFER) ) {
        return false; // 队员在边界以外很多
    }
    if( _visionLogger.visionValid(cycle - 1) ) {
        const RobotVisionData& lastRobot = _visionLogger.getVision(cycle - 1);
        if( lastRobot.Valid() ) {
            const double MAX_PLAYER_MOVE_DIST_PER_CYCLE = 10;
            const double MAX_PLAYER_ROTATE_ANGLE_PER_CYCLE = PARAM::Math::PI / 2;
            const CVector playerMoved = pos - lastRobot.RawPos();
            if( playerMoved.mod() > MAX_PLAYER_MOVE_DIST_PER_CYCLE ) {
                return false; // 走得太多，不可能，一定是看错了
            }
        }
    }
    return true;
}
void CRobotPredictor::predictLost(int cycle, const MobileVisionT & ball) {
    //cout<<cycle<<" ";
    // 图像当前帧丢车后的处理办法
    if( _visionLogger.visionValid(cycle - 1)) {
        //cout<<"in*****************************************************"<<endl;
        const RobotVisionData& lastCycle = _visionLogger.getVision(cycle - 1);
        RobotVisionData& thisCycle = _visionLogger.getVision(cycle);
        if( !lastCycle.Valid() ) {
            thisCycle.SetValid(false);
            return;
        }
        thisCycle.SetPos(lastCycle.Pos());
        //cout<<"x: "<<lastCycle.Pos().x()<<"     "<<"y: "<<lastCycle.Pos().y()<<endl;
        thisCycle.SetDir(lastCycle.Dir());
        //cout<<"dir: "<<lastCycle.Dir()<<endl;
        // 我方用命令代替速度
        if (_isHasRotation) {
            if( _commandLogger.commandValid(cycle - 1) ) {
                // 若上一帧发出过指令,用指令代替速度;
                const RobotCommandEffect& cmd = _commandLogger.getCommand(cycle - 1);
                CVector vel = CVector(cmd.vel.rotate(lastCycle.Dir()).x(), cmd.vel.rotate(lastCycle.Dir()).y());
                thisCycle.SetVel(vel);
                //cout<<"Vx: "<<cmd.vel.rotate(lastCycle.Dir()).x()<<"     "<<"Vy: "<<cmd.vel.rotate(lastCycle.Dir()).y()<<endl;
                thisCycle.SetRotVel(cmd.rot_speed);
                //cout<<"speedW: "<<cmd.rot_speed<<endl;
            } else {
                // 上一帧没有发出过指令,继续使用上一帧速度信息
                thisCycle.SetVel(lastCycle.Vel());
                thisCycle.SetRotVel(lastCycle.RotVel());
            }
        } else {
            // 对方用前一周期的速度代替当前速度(没有朝向信息)
            thisCycle.SetVel(lastCycle.Vel());
            thisCycle.SetRotVel(lastCycle.RotVel());
        }

        if( (lastCycle.RawPos() - ball.RawPos()).mod2() < 2500) {
            _collisionSimulator.reset(ball.Pos(), ball.Vel());
            _collisionSimulator.simulate(thisCycle, 1.0 / PARAM::Vision::FRAME_RATE);
        }
        thisCycle.SetPos(lastCycle.Pos() + thisCycle.Vel() / PARAM::Vision::FRAME_RATE);
        thisCycle.SetDir(Utils::Normalize(lastCycle.Dir() + thisCycle.RotVel() / PARAM::Vision::FRAME_RATE));
        thisCycle.SetValid(true);
    }
}
void CRobotPredictor::updateCommand(int cycle, const CPlayerCommand * cmd) {
    _commandLogger.setCommand(cycle, cmd->getAffectedVel(), cmd->getAffectedRotateSpeed(), cmd->getAffectedUseImu());
}
