#include "BezierTracking.h"
#include "GDebugEngine.h"
#include "parammanager.h"
#include <cmath>
#include "Global.h"

namespace  {
bool DEBUG = true;
double DISTANCE = 200;
double DELTA_T = 1.0/PARAM::Vision::FRAME_RATE;
double SPEEDCUT = 1.0;
double ACCCUT = 1.0;
double AVOID_DISTANCE = 1000;
}

BezierTracking::BezierTracking(){

}

double BezierTracking::polinomialX(double x){
    return _A0*powf(1-x, 3) + _A1*x*powf(1-x, 2) + _A2*powf(x, 2)*(1-x) + _A3*powf(x, 3);
}

double BezierTracking::polinomialY(double y){
    return _B0*powf(1-y, 3) + _B1*y*powf(1-y, 2) + _B2*powf(y, 2)*(1-y) + _B3*powf(y, 3);
}

CVector BezierTracking::Curvature(double u){
    if(abs(u-1)<1e-4) u = 0.999;
    double dxdu = -3*_A0*powf(1-u, 2)+(_A1*powf(1-u, 2)-2*_A1*u*(1-u))+(2*_A2*u*(1-u)-_A2*powf(u, 2))+3*_A3*powf(u, 2);
    double dydu = -3*_B0*powf(1-u, 2)+(_B1*powf(1-u, 2)-2*_B1*u*(1-u))+(2*_B2*u*(1-u)-_B2*powf(u, 2))+3*_B3*powf(u, 2);
    double dxdu2 = 6*_A0*(1-u)-2*_A1*(1-u)-2*_A1*(1-2*u)+2*_A2*(1-2*u)-2*_A2*u+6*_A3*u;
    double dydu2 = 6*_B0*(1-u)-2*_B1*(1-u)-2*_B1*(1-2*u)+2*_B2*(1-2*u)-2*_B2*u+6*_B3*u;
    double mod = powf(dxdu*dxdu + dydu*dydu, 3/2.0)/(dxdu*dydu2 - dydu*dxdu2);
    if(isnanl(mod) || qIsInf(mod)) return CVector(-dydu*1000, dxdu*1000).unit()*9999999;
//    if(dxdu*dydu2 - dydu*dxdu2 < 1e-32) return CVector(-dydu, dxdu).unit()*9999999;
    return CVector(-dydu*1000, dxdu*1000).unit()*powf(dxdu*dxdu + dydu*dydu, 3/2.0)/(dxdu*dydu2 - dydu*dxdu2);
}

BezierTracking::BezierTracking(CGeoPoint startPos, CGeoPoint endPos, CVector V0, CVector Vt, PlayerCapabilityT capability, double startTime){
    _startPos = CGeoPoint(startPos);
    _startTime = startTime;
    _targetPos = CGeoPoint(endPos);
    _maxAcc = capability.maxAccel;
    _maxspeed = capability.maxSpeed;
    _maxDec = capability.maxDec;
    _maxRot = capability.maxAngularSpeed;
    _maxRotAcc = capability.maxAngularAccel;
    // delete ugly trajectory
    _P1 = startPos + V0;
    _P2 = endPos + -Vt;
    checkPath();
    _A0 = startPos.x();
    _B0 = startPos.y();
    _A3 = endPos.x();
    _B3 = endPos.y();
    _A1 = _P1.x() * 3;
    _B1 = _P1.y() * 3;
    _A2 = _P2.x() * 3;
    _B2 = _P2.y() * 3;
    _pointNum = _startPos.dist(_targetPos)/20.0;
    generateUtTra(V0, Vt);
    last_index = 1;
    if(std::ceil(_expectedtime / DELTA_T * 1.5) > _pointNum){
       _pointNum = std::ceil(_expectedtime / DELTA_T * 1.5);
       generateUtTra(V0, Vt);
    }
}

BezierTracking::BezierTracking(CGeoPoint startPos, CGeoPoint endPos, CGeoPoint P1, CGeoPoint P2, CVector V0, CVector Vt, PlayerCapabilityT capability, double startTime){
    _startPos = CGeoPoint(startPos);
    _startTime = startTime;
    _targetPos = CGeoPoint(endPos);
    _maxAcc = capability.maxAccel;
    _maxspeed = capability.maxSpeed;
    _maxDec = capability.maxDec;
    _maxRot = capability.maxAngularSpeed;
    _maxRotAcc = capability.maxAngularAccel;
    // delete ugly trajectory
    _P1 = P1;
    _P2 = P2;
    _A0 = startPos.x();
    _B0 = startPos.y();
    _A3 = endPos.x();
    _B3 = endPos.y();
    _A1 = _P1.x() * 3;
    _B1 = _P1.y() * 3;
    _A2 = _P2.x() * 3;
    _B2 = _P2.y() * 3;
    _pointNum = _startPos.dist(_targetPos)/50.0;
    generateUtTra(V0, Vt);
    last_index = 1;
    if(std::ceil(_expectedtime / DELTA_T * 1.5) > _pointNum){
       _pointNum = std::ceil(_expectedtime / DELTA_T * 2.0);
       generateUtTra(V0, Vt);
    }
}

void BezierTracking::checkPath(){
    CVector P1_Start = _P1 - _startPos;
    CVector P2_P1 = _P2 - _P1;
    CVector Target_P2 = _targetPos - _P2;
    CVector Start_target = _targetPos - _startPos;
    double Dir1 = abs(P1_Start.theta(P2_P1));
    double Dir2 = abs(P2_P1.theta(Target_P2));
    double Dir3 = abs(Start_target.theta(Target_P2));
    if( Dir2 < M_PI/2.0){
        if(_P1.dist(_startPos)>10){
            CGeoLine startLine(_P1, _startPos);
            CGeoLine endLine(_P2, _targetPos);
            _P2 = endLine.Intersection(startLine);
        }
        else{
            if(Dir3 < M_PI/2.0){
                CGeoLine endLine(_P2, _targetPos);
                _P2 = endLine.projection(_startPos);
            }
            else{
                CGeoLine startLine(_startPos, _startPos+(_P2 - _targetPos));
                _P1 = startLine.projection(_P2);
            }
        }
    }
}

double BezierTracking::checkRotAcc(int start, int index){
    double rotAcc = 0;
    double transAcc = 0;
    double maxAcc = _maxAcc;
    double maxDec = _maxDec;
    int startIndex = start+1+index > _pointNum-1? _pointNum-1:start+1+index;
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_x(posList[startIndex], 7);
    }
    double maxSpeed = sqrt(maxAcc*Curvature(startIndex).mod());
    double u = 0;
    for(int i=startIndex-1;i>start;i--){
        u = i/_pointNum;
        rotAcc = maxSpeed*maxSpeed/Curvature(u).mod();
        if(rotAcc*rotAcc > (maxAcc*maxAcc)){
            GDebugEngine::Instance()->gui_debug_x(posList[i], 5);
            maxSpeed = sqrt(maxAcc*Curvature(u).mod());
        }
        else{
            transAcc = sqrt(maxDec*maxDec - rotAcc*rotAcc);
            maxSpeed += sqrt(maxSpeed*maxSpeed+transAcc*(distanceList[i+1]-distanceList[i]));
            maxSpeed = fmin(maxSpeed, _maxspeed);
        }
    }
    return maxSpeed;
}

double BezierTracking::checkRotAcc(int start, int index, double dudt){
    double rotAcc = 0;
    double transAcc = 0;
    double maxAcc = _maxAcc;
    double maxDec = _maxDec;
    double maxSpeed = dudt;
    double u = 0;
    double velocity_add = 0;
    for(int i=start+1;i<start+index+1&&i<_pointNum;i++){
        u = i/_pointNum;
        rotAcc = maxSpeed*maxSpeed/Curvature(u).mod();
        if(rotAcc*rotAcc > (maxAcc*maxAcc)){
            GDebugEngine::Instance()->gui_debug_x(posList[i], 5);
            maxSpeed = sqrt(maxAcc*Curvature(u).mod());
        }
        else{
            velocity_add += (distanceList[i]-distanceList[i-1])*sqrt(maxAcc*maxAcc-rotAcc*rotAcc);
        }
    }
    return sqrt(maxSpeed*maxSpeed+velocity_add);
}

void BezierTracking::generateUt(CVector V0, CVector Vt, double distance){
    _V0 = V0.mod();
    _Vt = Vt.mod();
    double MaxSpeed = _maxspeed;
    double Acc = _maxAcc;
    double Dec = _maxDec;

    if(_V0 >= MaxSpeed) _V0 = MaxSpeed - 0.01;
    if(_Vt >= MaxSpeed) _Vt = MaxSpeed - 0.01;

    // use double-s velocity planning
    // ignore a_r
    // first S
    // a = A_max*sin(phi*t); V = V0 + A_max/phi*(1-cos(pht*t));
    // a0 = 0; a_t1 = 0 -> phi*t1 = pi, t1 = pi/phi
    // Vt1 = V0 + A_max/phi * 2
    // distance1 = V0*t + A_max/phi*t - Amax/(phi)^2*sin(phi*t) = V0*pi/phi + A_max*pi/(phi)^2;
    // second -
    // a = 0
    // Vt2 = Vt1
    // distance2 = Vt1*(t2-t1)
    // third S
    // a = -A_max*sin(phi'*t);
    // a_t2 = 0; a_t3 = -A_max*sin(phi'*(t3-t2)) = 0; -> phi'*(t3-t2) = pi, (t3-t2) = pi/phi'
    // Vt2 = Vt1 = V0 - A_max/phi' * 2
    // Vt3 = Vt = Vt2 - A_max/phi' * (1-cos(pht'*(t3-t2))) = Vt2 - A_max/phi'
    // distance3 = Vt2*(t3-t2) - A_max/phi'*(t3-t2) - A_max/phi'^2 *sin(phi'(t3-t2))

    _phi_1 = 2*Acc/(MaxSpeed - _V0);
    _phi_2 = 2*Dec/(MaxSpeed - _Vt);
    double maxdistance_1 = _V0*M_PI/_phi_1 + Acc*M_PI/powf(_phi_1, 2);
    double maxdistance_2 = MaxSpeed*M_PI/_phi_2 - Dec*M_PI/powf(_phi_2, 2);
    if(distance>=maxdistance_1+maxdistance_2){
        _t1 = M_PI / _phi_1;
        _t2 = (distance - maxdistance_1 - maxdistance_2)/MaxSpeed + _t1;
        _t3 = M_PI / _phi_1 + _t2;
        _maxspeed = MaxSpeed;
        _distance1 = maxdistance_1;
        _distance2 = distance - maxdistance_2;
    }
    else{
        _maxspeed = std::sqrt(4*distance/(M_PI*(1/Acc+1/Dec))+powf(_V0, 2)+powf(_Vt, 2));
        _phi_1 = 2*Acc/(_maxspeed - _V0);
        _phi_2 = 2*Dec/(_maxspeed - _Vt);
        _t1 = M_PI / _phi_1;
        _t2 = _t1;
        _t3 = M_PI / _phi_2 + _t2;
        _distance1 = _V0*M_PI/_phi_1 + Acc*M_PI/powf(_phi_1, 2);
        _distance2 = _distance1;
    }
    _expectedtime = _t3;
}

void BezierTracking::generateUtTra(CVector V0, CVector Vt){
    _length = 0;
    posList.clear();
    distanceList.clear();
    posList.push_back(_startPos);
    distanceList.push_back(_length);
    double tempx, tempy;
    for(int i=1;i<_pointNum+1;i++){
        tempx = polinomialX(i/_pointNum);
        tempy = polinomialY(i/_pointNum);
        CGeoPoint tempPos(tempx, tempy);
        _length += tempPos.dist(posList[i-1]);
        distanceList.push_back(_length);
        posList.push_back(tempPos);
    }
    _V0 = V0.mod();
    _Vt = Vt.mod();
    double Acc = _maxAcc;
    double Dec = _maxDec;
    if(_V0 >= _maxspeed) _V0 = _maxspeed - 0.01;
    if(_Vt >= _maxspeed) _Vt = _maxspeed - 0.01;
    double maxdistance_1 = (_maxspeed*_maxspeed - V0.mod2())/(2*Acc);
    double maxdistance_2 = (_maxspeed*_maxspeed - Vt.mod2())/(2*Dec);
    double mindistance = abs(Vt.mod2()-V0.mod2())/(2*Acc);
    if (_length >= maxdistance_1+maxdistance_2){
        _t1 = (_maxspeed - _V0)/Acc;
        _t2 = (_length-maxdistance_1-maxdistance_2)/_maxspeed+_t1;
        _t3 = (_maxspeed - _Vt)/Dec+_t2;
        _distance1 = maxdistance_1;
        _distance2 = _length - maxdistance_2;
    }
    else if(_length > mindistance){
        _maxspeed =sqrt((_length+(V0.mod2())/(2*Acc)+(Vt.mod2())/(2*Dec))/(1/(2*Acc)+1/(2*Dec)));
        _t1 = (_maxspeed - _V0)/Acc;
        _t2 = _t1;
        _t3 = (_maxspeed - _Vt)/Dec+_t2;
        _distance1 = (_maxspeed*_maxspeed - V0.mod2())/(2*Acc);
        _distance2 = _distance1;
    }
    else{
        if(_Vt > _V0){
            _Vt = sqrt(_length*2*Acc + V0.mod2());
            _maxspeed = _Vt;
            _t1 = (_Vt - _V0)/Acc;
            _t2 = _t1;
            _t3 = _t2;
            _distance1 = _length;
            _distance2 = _distance1;
        }
        else{
            _Vt = sqrt(V0.mod2() - _length*2*Dec);
            _maxspeed = _V0;
            _t1 = 0;
            _t2 = _t1;
            _t3 = (_V0 - _Vt)/Dec;
            _distance1 = 0;
            _distance2 = _distance1;
        }
    }
    _expectedtime = _t3;
}

double BezierTracking::solute_T(double a, double b, double c, double x_initial){
    double x = x_initial;
    double x_new = 0;
    double y = 0;
    double y_ = 0;
    while(true){
        y = a*sin(x) + b*x + c;
        y_ = a*cos(x) + b;
        x_new = (0-y)/y_ + x;
        if(y < 1e-10) break;
        x = x_new;
    }
    return x_new;
}

CVector BezierTracking::getTrackingVelocity(CGeoPoint nowPos, CVector velocityNow, double usedtime){
    // find u(t) for nowPos and generate TargetVelocity
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_curve(_startPos, _P1, _P2, _targetPos, 3);
        GDebugEngine::Instance()->gui_debug_line(_startPos, _P1);
        GDebugEngine::Instance()->gui_debug_line(_targetPos, _P2);
        GDebugEngine::Instance()->gui_debug_line(_P1, _P2);
    }
    double u = 0;
    double index = 0;
    CGeoPoint targetPoint = getTrackingPoint(nowPos, velocityNow, u, index);
    GDebugEngine::Instance()->gui_debug_x(targetPoint, 3);
    double phit = 0;
    double dudt = 0;
    double targetVmod = 0;
    double dudtt = 0;
    CVector nextVelocity;
    if(u>=0.99){
        dudt = _Vt;
        u=0.99;
    }
    else{
        if(distanceList[index]<=_distance1){
            phit = usedtime*_phi_1;
//            phit = solute_T(-_maxAcc/powf(_phi_1, 2), _V0/_phi_1+_maxAcc/powf(_phi_1, 2), -distanceList[index], M_PI/2.0);
            dudtt = _maxAcc*sin(phit) >= 0? _maxAcc*sin(phit):0;
            targetVmod = _V0 + _maxAcc / _phi_1 * (1 - cos(phit));
    //        targetVmod = solute_T(_maxAcc/powf(_phi_1, 2), _V0/_phi_1+_maxAcc/powf(_phi_1, 2), -distanceList[index], M_PI/2.0);
        }
        else if(distanceList[index]<=_distance2){
            dudtt = 0;
            targetVmod = _maxspeed;
        }
        else{
            qDebug()<<"fuck3";
            phit = solute_T(_maxDec/powf(_phi_2, 2), _maxspeed/_phi_2-_maxDec/powf(_phi_2, 2), -distanceList[index]+_distance2, M_PI/2.0);
            dudtt = -_maxDec*sin(dudt)<0? -_maxDec*sin(dudt):0;
            targetVmod = _maxspeed - _maxDec / _phi_2*(1-cos(phit));
        }
        dudt = velocityNow.mod() + dudtt*DELTA_T;
        qDebug()<<velocityNow.mod()<<dudt;
    }
    double dxdu = -3*_A0*powf(1-u, 2)+(_A1*powf(1-u, 2)-2*_A1*u*(1-u))+(2*_A2*u*(1-u)-_A2*powf(u, 2))+3*_A3*powf(u, 2);
    double dydu = -3*_B0*powf(1-u, 2)+(_B1*powf(1-u, 2)-2*_B1*u*(1-u))+(2*_B2*u*(1-u)-_B2*powf(u, 2))+3*_B3*powf(u, 2);
//    else dudt = dudt+(targetVmod-dudt)*0.2;
//    std::vector<int> slide;
//    if(!checkRotAcc(index, 20, slide, dudt)){
//        dudt -= dudtt*DELTA_T;
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, 1000), QString("fix acc").toLatin1(), 4);
//    }
    nextVelocity = CVector(dxdu*1000, dydu*1000).unit()*dudt;
    CVector RotAcc = Curvature(u).unit()*velocityNow.mod2()/Curvature(u).mod();
    CVector targetRotAcc = Curvature(u).unit()*dudt*dudt/Curvature(u).mod();
    CVector PosError = targetPoint - nowPos;
    CVector VelocityError = nextVelocity - velocityNow;
    double tranAccmax = 0;
    if(_maxAcc*_maxAcc >= RotAcc.mod2()) tranAccmax = sqrt(_maxAcc*_maxAcc - RotAcc.mod2());
//    nextVelocity = nextVelocity - PosError /*- VelocityError*/;
    // Error_X' = Vx
    // Error_y' = Vy
    // x' = Ax + Bu, A = 0, B = I
    // target: min J = sum(x^T*x + u^T*u)
    // u*(t) = -I*B^T*P*x(t)
    // LQR min x = (error_X, error_Y)^T
    // consider kinematic limit
//    CVector RotAcc = CVector(dxdu2*dudt+dxdu*dudt2, dydu2*dudt+dydu*dudt2);
//    CVector targetAcc = (nextVelocity - velocityNow)/DELTA_T;
    nextVelocity = nextVelocity + PosError*3.0;
    dudtt = (nextVelocity.mod() - velocityNow.mod()) / DELTA_T;
    if(abs(dudtt) > tranAccmax){
        dudtt = copysign(tranAccmax, dudtt);
        nextVelocity = nextVelocity.unit()*(velocityNow.mod() + dudtt * DELTA_T);
    }
    nextVelocity = nextVelocity.mod() > _maxspeed ? nextVelocity.unit()*_maxspeed : nextVelocity;
    if(DEBUG){
//        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,0),QString("Acc: %1, %2").arg(targetAcc.x()).arg(targetAcc.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_line(nowPos, nowPos+nextVelocity, 4);
        GDebugEngine::Instance()->gui_debug_line(nowPos, targetPoint+RotAcc, 5);
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-400),QString("U: %1, index: %2, Point_num: %3").arg(u).arg(index).arg(_pointNum).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-600),QString("Pos Error: %1, %2").arg(PosError.x()).arg(PosError.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-800),QString("Vmode: %1, maxAcc: %2, _Vt: %3").arg(dudt).arg(_maxAcc).arg(_Vt).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1000),QString("RealRotAcc: %1, TargetRotAcc: %2, Radius: %3").arg(RotAcc.mod()).arg(targetRotAcc.mod()).arg(Curvature(u).mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1200),QString("Verror: %1, %2").arg(VelocityError.x()).arg(VelocityError.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1400),QString("dxdu: %1, dydu: %2").arg(dxdu).arg(dydu).toLatin1());
    }
    return nextVelocity;
//    return CVector(0, 0);
}

CVector BezierTracking::getTrackingVelocityTra(const PlayerPoseT start, double usedtime, double& RotVel){
    // find u(t) for nowPos and generate TargetVelocity
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_curve(_startPos, _P1, _P2, _targetPos, 3);
        GDebugEngine::Instance()->gui_debug_line(_startPos, _P1);
        GDebugEngine::Instance()->gui_debug_line(_targetPos, _P2);
        GDebugEngine::Instance()->gui_debug_line(_P1, _P2);
    }
    double u = 0;
    double index = 0;
    CGeoPoint nowPos = start.Pos();
    CVector velocityNow = start.Vel();
    CGeoPoint targetPoint = getTrackingPoint(nowPos, velocityNow, u, index);
    GDebugEngine::Instance()->gui_debug_x(targetPoint, 3);
    double dudt = 0;
    double targetVmod = 0;
    double dudtt = 0;
    double VelocityError = 0;
    double t_remain = DELTA_T;
    CVector nextVelocity;
    if(u>=0.999){
        dudt = _Vt;
        t_remain = 0;
        u=0.999;
    }
    else{
        if(distanceList[index]<=_distance1){
            dudtt = _maxAcc;
            targetVmod = sqrt(2*_maxAcc*distanceList[index] + _V0*_V0);
            t_remain = fmin((_distance1 - distanceList[index])/velocityNow.mod(), t_remain);
    //        targetVmod = solute_T(_maxAcc/powf(_phi_1, 2), _V0/_phi_1+_maxAcc/powf(_phi_1, 2), -distanceList[index], M_PI/2.0);
        }
        else if(distanceList[index]<=_distance2){
            dudtt = 0;
            targetVmod = _maxspeed;
        }
        else{
            dudtt = (_Vt*_Vt - velocityNow.mod2())/(2*(_length-distanceList[index]));
            t_remain = fmin((_length - distanceList[index])/(velocityNow.mod()+0.0001), t_remain);
            targetVmod = sqrt(1.8*_maxDec*(_length-distanceList[index]) + _Vt*_Vt);
            if(isnanl(targetVmod)) targetVmod = 0;
        }
//        VelocityError = targetVmod - velocityNow.mod();
        dudt = velocityNow.mod() + dudtt*t_remain;
        dudt = fmax(dudt, 0);
    }
    double maxSafeSpeed = checkRotAcc(index, 100, dudt);
    if(dudt > maxSafeSpeed){
        dudt = maxSafeSpeed;
        dudtt = (dudt - velocityNow.mod()) / t_remain;
    }
    double dxdu = -3*_A0*powf(1-u, 2)+(_A1*powf(1-u, 2)-2*_A1*u*(1-u))+(2*_A2*u*(1-u)-_A2*powf(u, 2))+3*_A3*powf(u, 2);
    double dydu = -3*_B0*powf(1-u, 2)+(_B1*powf(1-u, 2)-2*_B1*u*(1-u))+(2*_B2*u*(1-u)-_B2*powf(u, 2))+3*_B3*powf(u, 2);
//    else dudt = dudt+(targetVmod-dudt)*0.2;
//    std::vector<int> slide;
//    if(!checkRotAcc(index, 20, slide, dudt)){
//        dudt -= dudtt*DELTA_T;
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, 1000), QString("fix acc").toLatin1(), 4);
//    }
    double targetDir = CVector(dxdu, dydu).dir();
    nextVelocity = CVector(dxdu*1000, dydu*1000).unit()*dudt;
    CVector RotAcc = Curvature(u).unit()*velocityNow.mod2()/Curvature(u).mod();
    CVector PosError = targetPoint - nowPos;
    double tranAccmax = 0;
    if(_maxAcc*_maxAcc >= RotAcc.mod2()) tranAccmax = sqrt(_maxAcc*_maxAcc - RotAcc.mod2());
//    nextVelocity = nextVelocity - PosError /*- VelocityError*/;
    // Error_X' = Vx
    // Error_y' = Vy
    // x' = Ax + Bu, A = 0, B = I
    // target: min J = sum(x^T*x + u^T*u)
    // u*(t) = -I*B^T*P*x(t)
    // LQR min x = (error_X, error_Y)^T
    // consider kinematic limit
//    CVector RotAcc = CVector(dxdu2*dudt+dxdu*dudt2, dydu2*dudt+dydu*dudt2);
//    CVector targetAcc = (nextVelocity - velocityNow)/DELTA_T;
    _maxRotAcc = sqrt(_maxAcc*_maxAcc - RotAcc.mod2());
    _maxRotAcc = fmin(15, _maxRotAcc);
    PosError = PosError.mod() < 400? PosError:PosError.unit()*400;
    nextVelocity = nextVelocity + PosError*5.0;
    if(dudtt > tranAccmax){
        dudtt = tranAccmax;
        nextVelocity = nextVelocity.unit()*(velocityNow.mod() + dudtt * DELTA_T);
    }
//    double velocityY = 0;
//    MpcTracking(PosError.mod(), velocityY, start.Dir()-targetDir, RotVel, index, velocityNow.mod());
    bool isClock = RotAcc.theta(nextVelocity) > 0? true:false;
    double targetDirNow = CVector(dxdu*1000, dydu*1000).dir();
    nextVelocity = nextVelocity.mod() > _maxspeed ? nextVelocity.unit()*_maxspeed : nextVelocity;
//    RotVel = motionplanner->compute_rot(start.Dir(), Utils::Normalize(M_PI+targetDirNow), start.RotVel(),  _maxRotAcc/**velocityNow.mod2()/(_maxspeed*_maxspeed)*/, _maxRotAcc/**velocityNow.mod2()/(_maxspeed*_maxspeed)*/, _maxRot, isClock);
    RotVel = nextVelocity.dir();
    CVector targetRotAcc = Curvature(u).unit()*nextVelocity.mod2()/Curvature(u).mod();
    if(DEBUG){
//        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,0),QString("Acc: %1, %2").arg(targetAcc.x()).arg(targetAcc.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_line(nowPos, nowPos+nextVelocity, 4);
        GDebugEngine::Instance()->gui_debug_line(nowPos, targetPoint+Curvature(u), 5);
        GDebugEngine::Instance()->gui_debug_arc(nowPos, 200, nextVelocity.dir()/(2*M_PI)*360, RotVel/_maxRot*360, 6);
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-400),QString("U: %1, index: %2, Point_num: %3").arg(u).arg(index).arg(_pointNum).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-600),QString("Pos Error: %1, %2").arg(PosError.x()).arg(PosError.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-800),QString("Vmode: %1, maxAcc: %2, maxSafeSpeed: %3").arg(nextVelocity.mod()).arg(_maxAcc).arg(maxSafeSpeed).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1000),QString("RealRotAcc: %1, TargetRotAcc: %2, Radius: %3").arg(RotAcc.mod()).arg(targetRotAcc.mod()).arg(Curvature(u).mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1200),QString("Velocity Error: %1").arg(VelocityError).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1400),QString("dxdu: %1, dydu: %2, _Vt: %3").arg(dxdu).arg(dydu).arg(_Vt).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1600),QString("Rotvel: %1, RotAcc: %2, MaxRotVel: %3").arg(RotVel).arg(_maxRotAcc*velocityNow.mod2()/(_maxspeed*_maxspeed)).arg(_maxRot).toLatin1());
        if(isClock) GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1800),QString("Clock").toLatin1());
        else GDebugEngine::Instance()->gui_debug_msg(nowPos+CVector(100,-1800),QString("WiseClock").toLatin1());
    }
    return nextVelocity;
//    return CVector(0, 0);
}

CVector BezierTracking::getTrackingVelocity(CGeoPoint, CVector, PlayerCapabilityT capability, double, double &){

}

CGeoPoint BezierTracking::getTrackingPoint(double usedTime, double& u){
    return CGeoPoint(0, 0);
}

bool BezierTracking::CheckCollision(const CVisionModule* pvision, int vecNum){
    PlayerVisionT me = pvision->ourPlayer(vecNum);
    PlayerVisionT Obstacle;
    std::vector<CGeoPoint> obstacleList;
    for(int i=0; i<PARAM::ROBOTNUM; i++){
        Obstacle = pvision->theirPlayer(i);
        if(Obstacle.Valid()&&Obstacle.Pos().dist(me.Pos())<AVOID_DISTANCE){
            obstacleList.push_back(Obstacle.Pos());
        }
    }
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_arc(me.Pos(), AVOID_DISTANCE, 0, 360, 4);
    }
}

void BezierTracking::MpcTracking(double distance, double &velocity_Y, double dirDiff, double &rotVel, int index, double velocityNow){
    if(index+4>=_pointNum) return;
    Eigen::Matrix2d A = Eigen::Matrix2d::Identity();
    Eigen::Matrix2d B1, B2;
    Eigen::MatrixXd S(4,4);
    Eigen::MatrixXd A_(4,2);
    Eigen::Vector2d X(distance, dirDiff);
    A_ << A, A*A;
    std::cout<<X<<std::endl;
    B1 << (distanceList[index+2]-distanceList[index])/velocityNow, 0, 0, 1;
    B2 << (distanceList[index+4]-distanceList[index+2])/velocityNow, 0, 0, 1;
    S << B1, Eigen::Matrix2d::Zero(), A*B1, B2;
    std::cout<<S<<std::endl;
    std::cout<<-(S.transpose()*S).inverse()*S*A_<<std::endl;
    Eigen::Vector4d z = -(S.transpose()*S).inverse()*S*A_*X;
    std::cout<<z<<std::endl;
    velocity_Y = z[0];
    rotVel = z[1];
}

CGeoPoint BezierTracking::getTrackingPoint(CGeoPoint posNow, CVector velocityNow, double& u, double& index){
    double distance = 9999;
    index = _pointNum - 1;
    u = 1.0;
    for(int i=last_index;i<last_index+10;i++){
//        GDebugEngine::Instance()->gui_debug_x(posList[i], 5);
        if(posNow.dist(posList[i])<distance){
            distance = posNow.dist(posList[i]);
            index = i;
        }
    }
//    if(index <= last_index){
//        index = last_index + 1;
//        /*if(posNow.dist(posList[index])<PARAM::Vehicle::V2::PLAYER_SIZE*3) */last_index += 1;
//    }
    last_index = index;
    CGeoPoint trackingPoint = posList[index];
    u = index/_pointNum;
//    std::vector<double> Ux, Uy;
//    ShengJin(-_A0+_A1-_A2+_A3, 3*_A0-2*_A1+_A2, -3*_A0+_A1, _A0-trackingPoint.x(), Ux);
//    ShengJin(-_B0+_B1-_B2+_B3, 3*_B0-2*_B1+_B2, -3*_B0+_B1, _B0-trackingPoint.y(), Uy);
//    double min_delta = 0.1;
//    for(int i=0;i<Ux.size();i++){
//        qDebug()<<"Ux: "<<Ux[i];
//        for(int j=0;j<Uy.size();j++){
//            if(abs(Ux[i]-Uy[j])<min_delta&&Ux[i]>=0&&Ux[i]<=1.1){
//                min_delta = abs(Ux[i]-Uy[j]);
//                u = (Ux[i]+Uy[j])/2;
//            }
//        }
//    }
//    if(u>1) u = 1;
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_x(_P1, 6);
        GDebugEngine::Instance()->gui_debug_x(_P2, 6);
        GDebugEngine::Instance()->gui_debug_x(trackingPoint, 2);
        GDebugEngine::Instance()->gui_debug_line(posNow, trackingPoint, 4);
//        GDebugEngine::Instance()->gui_debug_msg(posNow, QString("point num: %1").arg(posList.size()).toLatin1());
    }
    return trackingPoint;
}

double BezierTracking::trackingError(CGeoPoint posNow, CVector velocityNow){
    double distance = 9999;
    for(int i=0;i<posList.size();i++){
//        GDebugEngine::Instance()->gui_debug_x(posList[i], 5);
        if(posNow.dist(posList[i])<distance){
            distance = posNow.dist(posList[i]);
        }
    }
    return distance;
}

double BezierTracking::expectedTime(){
    return _expectedtime;
}

void BezierTracking::ShengJin(double a,double b,double c,double d, std::vector<double> &X123)
{
    /************************************************************************/
    /* 盛金公式求解三次方程的解
       德尔塔f=B^2-4AC
    */
    /************************************************************************/
    double A=b*b-3*a*c;
    double B=b*c-9*a*d;
    double C=c*c-3*b*d;
    double f=B*B-4*A*C;
    double Y1,Y2;
    if (fabs(A)<1e-12 && fabs(B)<1e-12)//公式1
    {
        X123.push_back(-b/(3*a));
    }
    else if (fabs(f)<=1e-12)   //公式3
    {
        double K=B/A;
        X123.push_back(-b/a+K);
        X123.push_back(-K/2);
    }
    else if (f>1e-12)      //公式2
    {
        Y1=A*b+3*a*(-B+sqrt(f))/2;
        Y2=A*b+3*a*(-B-sqrt(f))/2;
        Y1=powf(Y1, 1/3.0);
        Y2=powf(Y2, 1/3.0);
        X123.push_back((-b-Y1-Y2)/(3*a));
    }
    else if (f<-1e-12)   //公式4
    {
        double T=(2*A*b-3*a*B)/(2*A*sqrt(A));
        double S=acos(T);
        X123.push_back((-b-2*sqrt(A)*cos(S/3))/(3*a));
        X123.push_back((-b+sqrt(A)*(cos(S/3)+sqrt(3.0)*sin(S/3)))/(3*a));
        X123.push_back((-b+sqrt(A)*(cos(S/3)-sqrt(3.0)*sin(S/3)))/(3*a));
    }
}

