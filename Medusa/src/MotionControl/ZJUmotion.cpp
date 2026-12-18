#include "ZJUmotion.h"
#include <GDebugEngine.h>
#include "parammanager.h"
#include "math.h"
#include "QDateTime"
#include "parammanager.h"
#include <fstream>
#include <eigen3/Eigen/Core>
#include <eigen3/Eigen/Dense>

namespace  {
bool Debug = true;
double STOP_TIME = 1.0/PARAM::Vision::FRAME_RATE*2;
int COMMUNICATE_DECAY = 0;
double Delta_T = 1/PARAM::Vision::FRAME_RATE+0.01;
double Velocity_Decay = 0;
bool is_sim = false;
bool save_command = false;
double REPLAN_DISTANCE = 700;
double PRECISE = 100;
double MERGEDISTANCE = 50;
double DIST_REACH_CRITICAL = 200;
//double maxpaybackmod = 200;
//double maxpaybackdistance = 1500;
}

CZJUmotion::CZJUmotion(){
    ZSS::ZParamManager::instance()->loadParam(is_sim,"Alert/IsSimulation",false);
    for(int i=0; i<PARAM::ROBOTNUM;i++){
        destination[i] = new CGeoPoint(9999, 9999);
        startPoint[i] = new CGeoPoint(0, 0);
        startDir[i] = 0;
        nextPose[i] = new PlayerPoseT();
        nextPose[i]->SetRotVel(0);
        nextPose[i]->SetVel(0, 0);
        expectedTime[i] = 0;
        startTime[i] = 0;
        usedTime[i] = 0;
        BezierCurve[i] = new BezierTracking();
    }
    ZSS::ZParamManager::instance()->loadParam(save_command, "Alert/SaveCommand", false);
}

double CZJUmotion::GetExpectedTime(int Vecnum){
    if(Vecnum>=PARAM::ROBOTNUM) return -1;
    return expectedTime[Vecnum];
}

void CZJUmotion::Generatelocalvelocity(CVector globalVelcoty, int VecNum, double dirnow){
    dirnow += VisionModule::Instance()->previousRotCommand(VecNum, -1)*COMMUNICATE_DECAY*Delta_T;
    CVector tempVelocity = globalVelcoty.rotate(-dirnow);
    localVelocity[VecNum].setVector(tempVelocity.x(), tempVelocity.y());
}

CVector CZJUmotion::Getlocalvelocity(int VecNum){
    return localVelocity[VecNum];
}

CVector CZJUmotion::SlidePayBack(int VecNum, CVector Velocity, CGeoPoint now, double dirnow){
    CVector lastVelocity = VisionModule::Instance()->previousCommand(VecNum, Velocity_Decay).vel;
//    CGeoPoint lastPoint = VisionModule::Instance()->ourPlayer(VisionModule::Instance()->getCycle()-Velocity_Decay, VecNum).Pos();
//    CGeoPoint nextPoint = VisionModule::Instance()->ourPlayer(VisionModule::Instance()->getCycle()-Velocity_Decay+1, VecNum).Pos();
    CVector payback;
    CVector error = Velocity - lastVelocity;
    Eigen::Matrix3d Fmatrix;
    CGeoLine targetLine(*startPoint[VecNum], *destination[VecNum]);
    CGeoPoint targetPoint = targetLine.projection(now);
    if(Debug) GDebugEngine::Instance()->gui_debug_x(targetPoint, 5);
    CVector slide = now - targetPoint;
//    CVector slide = nextPoint - lastPoint + lastVelocity * 1/PARAM::Vision::FRAME_RATE;
    if(slide.mod()<20) return CVector(0, 0);
    Fmatrix << cos(dirnow)*usedTime[VecNum], -sin(dirnow)*usedTime[VecNum], -slide.y(),
               sin(dirnow)*usedTime[VecNum], cos(dirnow)*usedTime[VecNum], slide.x(),
               0, 0, 1;
    Eigen::Vector3d Xt;
    Xt << slide.x(), slide.y(), 0;
    Eigen::Vector3d delta_u;
    delta_u = Fmatrix.inverse() * Xt;
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -800), QString("velocity error: %1, %2").arg(error.x()).arg(error.y()).toLatin1());
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -1000), QString("added velocity: %1, %2, %3").arg(delta_u[0]).arg(delta_u[1]).arg(Fmatrix.determinant()).toLatin1());
    payback = CVector(-delta_u[0], -delta_u[1]);
//    if (payback.mod()>maxpaybackmod) payback = payback.unit()*maxpaybackmod;
    return payback;
}

double CZJUmotion::compute_rot(double dir_now, double dir_target, double rotvel_now, double rotvel_target, double acc, double dec, double maxspeed, double& expectedTime){
//    see you tomorrow...
    double Clockwise_Time = 0;
    double Counterclockwise_Time = 0;
    double Clockwise_distance = dir_target - dir_now > 0? dir_target - dir_now: 2*M_PI + dir_target - dir_now;
    double Counterclockwise_distance = dir_target - dir_now > 0? -2*M_PI + dir_target - dir_now: dir_target - dir_now;
    double Clockwise_velocity = 0;
    double Counterclockwise_velocity = 0;
    double acc_factor = is_sim? 2.0:1.5;
    compute_1d(Clockwise_distance*1000.0, rotvel_now*1000.0, acc*1000.0/acc_factor, dec*1000.0/acc_factor, maxspeed*1000.0/acc_factor, Clockwise_velocity, Clockwise_Time, 1/PARAM::Vision::FRAME_RATE+0.01, false);
    compute_1d(Counterclockwise_distance*1000.0, rotvel_now*1000.0, acc*1000.0/acc_factor, dec*1000.0/acc_factor, maxspeed*1000.0/acc_factor, Counterclockwise_velocity, Counterclockwise_Time,  1/PARAM::Vision::FRAME_RATE+0.01, false);
    double next_velocity = Clockwise_Time > Counterclockwise_Time ? Counterclockwise_velocity:Clockwise_velocity;
    double maxtime = Clockwise_Time > Counterclockwise_Time ? Counterclockwise_Time:Clockwise_Time;
    expectedTime = maxtime;
    return next_velocity/1000.0;
}

double CZJUmotion::compute_rot(double dir_now, double dir_target, double rotvel_now, double acc, double dec, double maxspeed, bool isClock){
//    see you tomorrow...
    double Rotdistance;
    double RotTime = 0;
    double RotVelocity = 0;
    if(isClock){
        Rotdistance = dir_target - dir_now > 0? dir_target - dir_now: 2*M_PI + dir_target - dir_now;
    }
    else{
        Rotdistance =  dir_target - dir_now > 0? -2*M_PI + dir_target - dir_now: dir_target - dir_now;
    }
    double acc_factor = is_sim? 2.0:1.5;
    compute_1d(Rotdistance*1000.0, rotvel_now*1000.0, acc*1000.0/acc_factor, dec*1000.0/acc_factor, maxspeed*1000.0/acc_factor, RotVelocity, RotTime, 1/PARAM::Vision::FRAME_RATE, false);
    return RotVelocity/1000.0;
}

bool CZJUmotion::compute_1d(double distance, double V0, double acc, double dec, double maxSpeed, double& nextspeed, double& expectedTime,  double delta_T, bool is_X){
    // if maxtime is bigger than 0, the totaltime should be equal to the maxtime, otherwise there is no constraint
    double STOP_DISTANCE = fmin(V0*STOP_TIME/2.0,PRECISE);
    if(abs(distance)<=STOP_DISTANCE){
        nextspeed = 0;
        expectedTime += 0;
//        if(Debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 400), QString("mode: -1 %1").arg(V0).toLatin1());
        return true;
    }
    if(distance < 0){
        compute_1d(-distance, -V0, acc, dec, maxSpeed, nextspeed, expectedTime, delta_T, is_X);
        nextspeed = -nextspeed;
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(is_X*1000, 1400), QString("distance < 0").toLatin1());
        return true;
    }
    if(V0<0){
        nextspeed = fmin(V0 + dec * delta_T, 0);
        expectedTime += abs(V0/dec);
        double temp;
        compute_1d(distance+V0*V0/(2*dec), 0, acc, dec, maxSpeed, temp, expectedTime, delta_T, is_X);
        return true;
    }
    else{
        // add extra distance to stop in advance
        if(distance<V0*V0/(2*dec)){
            nextspeed = fmax(V0 - dec * delta_T, 0);
            expectedTime += (V0 + sqrt(V0*V0 - 2*dec*(distance))) / dec;
            if(Debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(is_X*1000, 400), QString("mode: 1 %1").arg(V0).toLatin1());
            return true;
        }
        if(distance >= ((maxSpeed*maxSpeed - V0*V0)/(2.0*acc) + maxSpeed*maxSpeed/(2.0*dec))){
            nextspeed = fmin(V0 + acc * delta_T, maxSpeed);
            expectedTime += (maxSpeed - V0)/acc + maxSpeed / dec + (distance - maxSpeed*maxSpeed/(2*dec) - (maxSpeed*maxSpeed-V0*V0)/(2*acc))/maxSpeed;
            if(Debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(is_X*1000, 600), QString("mode: 2 %1").arg(V0).toLatin1());
            return true;
        }
        else{
            double vtemp = sqrt((distance + V0*V0/(2.0*acc))/(1/(2.0*acc)+1/(2.0*dec)));
            nextspeed = fmin(vtemp, V0 + acc * delta_T);
            nextspeed = fmin(maxSpeed, nextspeed);
            expectedTime += (vtemp - V0)/acc + vtemp/dec;
            if(Debug){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(is_X*1000, 800), QString("mode: 3 %1").arg(V0).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(is_X*1000, 1000), QString("Velocity: %1").arg(nextspeed).toLatin1());
            }
            return true;
        }
    }
}

double CZJUmotion::DistancetoTrajectory(int VecNum, CGeoPoint nowPos, CVector velocityNow){
    return BezierCurve[VecNum]->trackingError(nowPos, velocityNow);
}

void CZJUmotion::BeziertoPoint(const PlayerPoseT start, const PlayerPoseT target, const PlayerCapabilityT capability, bool useImu, int Vecnum, CGeoPoint P1, CGeoPoint P2){
    CVector nextVelocity;
    double rotVel = 0;
    CVector initialVelocity = start.Vel();
    CVector targetVelocity = target.Vel();
    QDateTime UTC(QDateTime::currentDateTimeUtc());
    bool PlanNew = false;
    //judge if plan new trajectory
    if((target.Pos().dist(*destination[Vecnum])>MERGEDISTANCE || REPLAN_DISTANCE<DistancetoTrajectory(Vecnum, start.Pos(), start.Vel()))){
        startPoint[Vecnum]->setX(start.Pos().x());
        startPoint[Vecnum]->setY(start.Pos().y());
        startDir[Vecnum] = start.Dir();
        destination[Vecnum]->setX(target.Pos().x());
        destination[Vecnum]->setY(target.Pos().y());
        PlanNew = true;
    }
    if(PlanNew){
        startTime[Vecnum] = UTC.toMSecsSinceEpoch();
        qDebug()<<"Plan New";
        usedTime[Vecnum] = 0;
        delete BezierCurve[Vecnum];
        if(Utils::IsInFieldV2(P1) && Utils::IsInFieldV2(P2)){
            BezierCurve[Vecnum] = new BezierTracking(start.Pos(), target.Pos(), P1, P2, start.Vel(), target.Vel(), capability, startTime[Vecnum]);
        }
        else BezierCurve[Vecnum] = new BezierTracking(start.Pos(), target.Pos(), start.Vel(), target.Vel(), capability, startTime[Vecnum]);
        expectedTime[Vecnum] = BezierCurve[Vecnum]->expectedTime();
    }
//    qDebug()<<"Start!!!"<<st19art.Pos().dist(target.Pos());
    double dist = start.Pos().dist(target.Pos());
    if(dist>PRECISE) usedTime[Vecnum] = (UTC.toMSecsSinceEpoch()-startTime[Vecnum])/1000;
    CVector trackingVelocity = BezierCurve[Vecnum]->getTrackingVelocityTra(start, usedTime[Vecnum], rotVel);
    if(dist<DIST_REACH_CRITICAL){
        if (dist <= DIST_REACH_CRITICAL) {
            trackingVelocity = trackingVelocity * sqrt(dist / DIST_REACH_CRITICAL);
        }
    }
    if(Debug){
//        GDebugEngine::Instance()->gui_debug_arc(target.Pos(), maxpaybackdistance, 0, 360, 3);
        GDebugEngine::Instance()->gui_debug_line(start.Pos(), start.Pos()+trackingVelocity,6);
        GDebugEngine::Instance()->gui_debug_line(*destination[Vecnum], *destination[Vecnum]+CVector(cos(target.Dir()), sin(target.Dir()))*200, 4);
//        GDebugEngine::Instance()->gui_debug_line(start.Pos(), start.Pos()+MPCpayback*200, 4);
        GDebugEngine::Instance()->gui_debug_line(*destination[Vecnum], *startPoint[Vecnum]);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -400), QString("expectedTime: %1").arg(expectedTime[Vecnum]).toLatin1());
        GDebugEngine::Instance()->gui_debug_x(*startPoint[Vecnum]);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -600), QString("usedTime: %1").arg(usedTime[Vecnum]).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -800), QString("Send Velocity: %1, %2").arg(trackingVelocity.x()).arg(trackingVelocity.y()).toLatin1());
    }
    nextPose[Vecnum]->SetVel(trackingVelocity.x(), trackingVelocity.y());
    if(!useImu){
//        double temp;
//        rotVel = compute_rot(start.Dir(), target.Dir(), start.RotVel(), target.RotVel(), capability.maxAngularAccel, capability.maxAngularDec, capability.maxAngularSpeed, temp);
//        if ((fabs(Utils::Normalize(start.Dir() - target.Dir())) <= PARAM::Math::PI * 5 / 180)) {
//            rotVel /= 2;
//        }
        nextPose[Vecnum]->SetRotVel(rotVel);
    }
    Generatelocalvelocity(trackingVelocity, Vecnum, start.Dir());
    if (save_command){
        std::ofstream file ("BezierCommand",std::ios::app);
        qint64 current_time = UTC.toMSecsSinceEpoch();
        if(file.is_open()){
            file<<Vecnum<<" "<<" "<<current_time<<" "<<trackingVelocity.x()<<" "<<trackingVelocity.y()<<" "<<rotVel<<std::endl;
            file.close();
        }
        else {
            qDebug() << "file write error";
        }
    }
}



