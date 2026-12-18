#include "Casillas.h"
#include "parammanager.h"
#include "VisionModule.h"
#include "BallSpeedModel.h"
#include "GDebugEngine.h"
#include "Factory.h"
#include "Global.h"
#include <complex>

namespace  {
    bool DEBUG = true;
    const static int MIN_X = -PARAM::Field::PITCH_LENGTH/2;
    const static int MAX_X = -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH;
    const static int MIN_Y = -PARAM::Field::PENALTY_AREA_WIDTH/2;
    const static int MAX_Y = PARAM::Field::PENALTY_AREA_WIDTH/2;
    const double PENALTY_PADDING = 0;
    const CGeoPoint PENALTY_LEFT_UP(MAX_X-PENALTY_PADDING,MIN_Y+PENALTY_PADDING);
    const CGeoPoint PENALTY_RIGHT_DOWN(MIN_X+PENALTY_PADDING,MAX_Y-PENALTY_PADDING);
    const CGeoRectangle PENALTY(PENALTY_LEFT_UP,PENALTY_RIGHT_DOWN);

    const CGeoPoint OUR_GOAL(-PARAM::Field::PITCH_LENGTH/2,0);
    const CGeoPoint LEFT_GOAL_POST(-PARAM::Field::PITCH_LENGTH/2,-PARAM::Field::GOAL_WIDTH/2 - 2);
    const CGeoPoint RIGHT_GOAL_POST(-PARAM::Field::PITCH_LENGTH/2,PARAM::Field::GOAL_WIDTH/2 + 2);
    const CGeoSegment GOAL_LINE(LEFT_GOAL_POST,RIGHT_GOAL_POST);

    const CGeoCirlce STAND_CIRCLE(OUR_GOAL, PARAM::Field::GOAL_WIDTH/2-PARAM::Vehicle::V2::PLAYER_SIZE);
    PlayerCapabilityT GOALIE_CAPABILITY;
    static double FRICTION;
}

Casillas::Casillas():_state(NOTHING){
    ZSS::ZParamManager::instance()->loadParam(DEBUG,"Debug/Casillas",false);
    ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxAccel        ,"CGotoPositionV2/MGoalieAcc"   ,600*10);
    ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxSpeed        ,"CGotoPositionV2/MGoalieSpeed" ,300*10);
    ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxAngularAccel ,"CGotoPositionV2/RotationAcc"  ,15 );
    ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxAngularSpeed ,"CGotoPositionV2/RotationSpeed",15 );
    ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxDec          ,"CGotoPositionV2/MGoalieDec"   ,600*10);
    ZSS::ZParamManager::instance()->loadParam(GOALIE_CAPABILITY.maxAngularDec   ,"CGotoPositionV2/RotationAcc"  ,15 );
    bool IS_SIMULATION;
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    if (IS_SIMULATION)
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);
    _flag = PlayerStatus::NOT_AVOID_PENALTY | PlayerStatus::NOT_AVOID_THEIR_VEHICLE | PlayerStatus::NOT_AVOID_OUR_VEHICLE;
//    nextCommand = CPlayerSpeedV2(0, 0, 0, 0, 1, 0, _flag);
    _nextCommand = CVector(0, 0);
}

void Casillas::checkState(const CVisionModule *pVision){
    bool ball_valid = pVision->ball().Valid();
    auto ball = ball_valid? pVision->ball().RawPos(): pVision->ball().Pos();
    CVector ball_velocity = ball_valid? pVision->ball().RawVel():pVision->ball().Vel();
    ball_velocity = ball_velocity.mod() > 8000? ball_velocity.unit()*8000: ball_velocity;
    // fix simulator bug
    if(ball_velocity.mod() == 0){
        _state = NOTHING;
        return;
    }
    CGeoLine ball_line(ball,BallSpeedModel::Instance()->posForTime(9999,pVision));
    CGeoSegment ball_predict(ball, BallSpeedModel::Instance()->posForTime(9999,pVision));
    CGeoLineRectangleIntersection ball_penalty(ball_line, PENALTY);
//    if(ball.x() > 0) _state = NOTHING;
    if(ball_penalty.intersectant()){
        if(_state != NOZEROSAVE && _state != ZEROSAVE) generateSavePoint(ball, ball_velocity);
    }
    else _state = NOTHING;

}

void Casillas::showBallLine(CGeoPoint ballPos){
    GDebugEngine::Instance()->gui_debug_arc(OUR_GOAL, PARAM::Field::GOAL_WIDTH/2-PARAM::Vehicle::V2::PLAYER_SIZE, 0, 360, 3);
    GDebugEngine::Instance()->gui_debug_line(ballPos, LEFT_GOAL_POST);
//    CVector ballvel1 = (LEFT_GOAL_POST - ballPos).unit()*3000;
    GDebugEngine::Instance()->gui_debug_line(ballPos, RIGHT_GOAL_POST);
//    CVector ballvel2 = (RIGHT_GOAL_POST - ballPos).unit()*3000;
//    CGeoPoint temp;
//    generateSavePoint(ballPos, ballvel1);
//    generateSavePoint(ballPos, ballvel2);
}

bool Casillas::generateSavePoint(CGeoPoint ballPos, CVector ballVel){
    int player = task().executor;
    CGeoLine ball_line(ballPos, ballPos + ballVel*10);
    CGeoPoint projection = ball_line.projection(vision->ourPlayer(player).Pos());
    double height = projection.dist(vision->ourPlayer(player).Pos());
    double projectionTime = 0;
    double ballprojectionTime = BallSpeedModel::Instance()->timeForVelocityDist(ballVel, projection.dist(ballPos));
    double nextVelocity = 0;
    compute_1d(fmax(height-PARAM::Vehicle::V2::PLAYER_SIZE,0), 0, GOALIE_CAPABILITY.maxAccel, GOALIE_CAPABILITY.maxDec, GOALIE_CAPABILITY.maxSpeed, nextVelocity, projectionTime, 1.0/PARAM::Vision::FRAME_RATE, true);
    double mintime = 999;
    if(height < PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER){
        _savePos = projection;
        mintime = 0;
    }
    else if(ballprojectionTime > projectionTime){
        _savePos = projection;
        mintime = ballprojectionTime;
        _state = ZEROSAVE;
    }
    else{
        CVector ball_me = vision->ourPlayer(player).Pos() - ballPos;
        double dir = ballVel.theta(ball_me);
        CVector nowVelocity = vision->ourPlayer(player).Vel();
        double length = ball_me.mod()*(height - PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER)/height;
        vector<double> timeList;
        if(Ferrari((pow(FRICTION,2.0)-pow(GOALIE_CAPABILITY.maxAccel,2.0))/4.0, -FRICTION*ballVel.mod(), ballVel.mod2()+cos(dir)*FRICTION*length, -cos(dir)*2*length*ballVel.mod(),length*length, timeList)){
            for(int i=0;i<timeList.size();i++){
                if(mintime > timeList[i] && timeList[i] >= 0) mintime = timeList[i];
            }
        }
        _savePos = BallSpeedModel::Instance()->posForVelocityTime(ballVel, mintime*PARAM::Vision::FRAME_RATE);
        _state = NOZEROSAVE;
    }
    if(_savePos.x()<OUR_GOAL.y()) _savePos = CGeoLineLineIntersection(ball_line, CGeoLine(LEFT_GOAL_POST, RIGHT_GOAL_POST)).IntersectPoint();
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_msg(ballPos, QString("getballTime: %1").arg(mintime).toLatin1());
        GDebugEngine::Instance()->gui_debug_line( vision->ourPlayer(player).Pos(), _savePos, 5);
        GDebugEngine::Instance()->gui_debug_x(_savePos, 4);
    }
//    double Vx = nowVelocity*targetVelocityDir.unit();
//    double Vy = nowVelocity.mod()*sin(nowVelocity.theta(targetVelocityDir));
//    double expectedTime = 0;
//    double nextSpeed;
//    compute_1d(targetVelocityDir.mod(), Vx, GOALIE_CAPABILITY.maxAccel, GOALIE_CAPABILITY.maxDec, GOALIE_CAPABILITY.maxSpeed, nextSpeed, expectedTime, 1/PARAM::Vision::FRAME_RATE, true);
}

bool Casillas::Ferrari(double a, double b, double c, double d, double e, vector<double>& solution){
    complex<double> alpha = -3*pow(b/a,2)/8.0+c/a;
    cout<<alpha<<endl;
    complex<double> beta = pow(b/a,3)/8.0 - b*c/pow(a,2)/2.0 + d/a;
    cout<<beta<<endl;
    complex<double> gamma = -3*pow(b/a,4)/256.0 + pow(b,2)*c/pow(a,3)/16.0 - b*d/pow(2*a,2) + e/a;
    cout<<gamma<<endl;
    if(abs(beta) < 1e-9){
        complex<double> x = b/a/4.0 + sqrt((-alpha+sqrt(pow(alpha,2)-4.0*gamma))/2.0);
        if(abs(x.imag())<1e-9)
        solution.push_back(x.real());
        x = b/a/4.0 - sqrt((-alpha+sqrt(pow(alpha,2)-4.0*gamma))/2.0);
        if(abs(x.imag())<1e-9)
        solution.push_back(x.real());
        x = b/a/4.0 + sqrt((-alpha-sqrt(pow(alpha,2)-4.0*gamma))/2.0);
        if(abs(x.imag())<1e-9)
        solution.push_back(x.real());
        x = b/a/4.0 - sqrt((-alpha-sqrt(pow(alpha,2)-4.0*gamma))/2.0);
        if(abs(x.imag())<1e-9)
        solution.push_back(x.real());
        if(solution.size() > 0) return true;
        return false;
    }
    complex<double> P = -pow(alpha,2)/12.0 - gamma;
    cout<<P<<endl;
    complex<double> Q = -pow(alpha,3)/108.0 + alpha*gamma/3.0 - pow(beta,2)/8.0;
    cout<<Q<<endl;
    complex<double> R = Q/2.0 + sqrt(pow(Q/2.0,2)+pow(P/3.0,3));
    cout<<R<<endl;
    complex<double> U = pow(R, 1.0/3.0);
    cout<<U<<endl;
    complex<double> temp = 0;
    if(abs(U) > 1e-9) temp = P/(3.0*U);
    complex<double> y = -5.0*alpha/6.0 - U + temp;
    temp = sqrt(alpha+y*2.0);
    complex<double> x = -b/a/4.0 + (temp + sqrt(-(3.0*alpha+2.0*y+2.0*beta/temp)))/2.0;
    if(abs(x.imag())<1e-9)
    solution.push_back(x.real());
    x = -b/a/4.0 + (temp - sqrt(-(3.0*alpha+2.0*y+2.0*beta/temp)))/2.0;
    if(abs(x.imag())<1e-9)
    solution.push_back(x.real());
    x = -b/a/4.0 + (-temp + sqrt(-(3.0*alpha+2.0*y-2.0*beta/temp)))/2.0;
    if(abs(x.imag())<1e-9)
    solution.push_back(x.real());
    x = -b/a/4.0 + (-temp - sqrt(-(3.0*alpha+2.0*y-2.0*beta/temp)))/2.0;
    if(abs(x.imag())<1e-9)
    solution.push_back(x.real());
    if(solution.size() > 0) return true;
    return false;
}

bool Casillas::checkavailable(const CVisionModule *pVision, CVector& nextSpeed){
    if(abs((_savePos - vision->ball().Pos()).theta(vision->ball().Vel()))>0.1) return false;
    double balltime = BallSpeedModel::Instance()->timeForDist((_savePos-vision->ball().RawPos()).mod(), pVision);
    auto self = pVision->ourPlayer(task().executor);
    double mytime = 0;
    CVector distance = _savePos-self.Pos()-(_savePos-self.Pos()).unit()*PARAM::Vehicle::V2::PLAYER_SIZE;
    nextSpeed = self.Vel()+distance.unit()*GOALIE_CAPABILITY.maxAccel/PARAM::Vision::FRAME_RATE;
    return true;
    double V0 = self.Vel() * distance.unit();
    if(V0*balltime + GOALIE_CAPABILITY.maxAccel*balltime*balltime/2.0 < (distance.mod()-PARAM::Vehicle::V2::PLAYER_SIZE)){
        nextSpeed = self.Vel()+distance.unit()*GOALIE_CAPABILITY.maxAccel/PARAM::Vision::FRAME_RATE;
        return false;
    }
    else if(V0*balltime - GOALIE_CAPABILITY.maxDec*balltime*balltime/2.0 > (distance.mod() + PARAM::Vehicle::V2::PLAYER_SIZE)){
        nextSpeed = self.Vel() - distance.unit()*GOALIE_CAPABILITY.maxDec/PARAM::Vision::FRAME_RATE;
        return false;
    }
    else{
        if(V0*balltime < distance.mod()) nextSpeed = self.Vel()+distance.unit()*GOALIE_CAPABILITY.maxAccel/PARAM::Vision::FRAME_RATE;
        else nextSpeed = self.Vel() - distance.unit()*GOALIE_CAPABILITY.maxDec/PARAM::Vision::FRAME_RATE;
    }
    return true;
}

void Casillas::plan(const CVisionModule *pVision){
    checkState(pVision);
    bool ball_valid = pVision->ball().Valid();
    auto ball = ball_valid? pVision->ball().RawPos(): pVision->ball().Pos();
    auto self = pVision->ourPlayer(task().executor);
    CGeoLine ball_speed_line(ball,BallSpeedModel::Instance()->posForTime(9999,pVision));
    if(DEBUG) showBallLine(ball);
    CGeoSegment ball_line(ball,BallSpeedModel::Instance()->posForTime(9999,pVision));
    if(!ball_line.IsSegmentsIntersect(GOAL_LINE)){
        CVector line1 = LEFT_GOAL_POST - ball;
        CVector line2 = RIGHT_GOAL_POST - ball;
        ball_line = CGeoSegment(ball, ball+(line1.unit()+line2.unit())*8000);
    }
    CGeoSegmentCircleIntersection stand_candidate;
    CGeoPoint stand_Pos;
    TaskT newTask(task());
    CVector nextVelocity(0,0);
    double ballprojectionTime = 0;
    double targetTime = 0;
    double velocityMod = 0;
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_msg(self.Pos()+CVector(100,0), QString("state: %1").arg(_state).toLatin1());
    }
    switch (_state) {
    case NOTHING:
        stand_candidate = CGeoSegmentCircleIntersection(ball_line, STAND_CIRCLE);
        if(stand_candidate.size() == 1) stand_Pos = stand_candidate.point1();
        else{
            double distance1 = ball.dist(stand_candidate.point1());
            double distance2 = ball.dist(stand_candidate.point2());
            stand_Pos = distance1 < distance2 ? stand_candidate.point1(): stand_candidate.point2();
        }
        if(stand_Pos.y()<-PARAM::Field::PITCH_LENGTH/2.0+PARAM::Vehicle::V2::PLAYER_SIZE) stand_Pos.setY(-PARAM::Field::PITCH_LENGTH/2.0+PARAM::Vehicle::V2::PLAYER_SIZE);
        newTask.player.pos = stand_Pos;
        newTask.player.vel = CVector(0,0);
        newTask.player.angle = (ball - stand_Pos).dir();
        newTask.player.flag = _flag;
        setSubTask(TaskFactoryV2::Instance()->GotoPosition(newTask));
        break;
    case NOZEROSAVE:
        if(checkavailable(pVision, nextVelocity)) _nextCommand = nextVelocity.rotate(-self.Dir());
        else{
            generateSavePoint(ball, pVision->ball().Vel());
            checkavailable(pVision, nextVelocity);
            _nextCommand = nextVelocity.rotate(-self.Dir());
        }
        if(DEBUG){
            GDebugEngine::Instance()->gui_debug_line(self.Pos(), _savePos, 5);
            GDebugEngine::Instance()->gui_debug_x(_savePos, 4);
        }
        break;
    case ZEROSAVE:
        stand_Pos = ball_speed_line.projection(self.Pos());
        ballprojectionTime = BallSpeedModel::Instance()->timeForVelocityDist(pVision->ball().Vel(), stand_Pos.dist(ball));
        compute_1d(stand_Pos.dist(self.Pos()), self.Vel()*(stand_Pos-self.Pos()).unit(), GOALIE_CAPABILITY.maxAccel, GOALIE_CAPABILITY.maxDec, GOALIE_CAPABILITY.maxSpeed, velocityMod, targetTime, 1.0/PARAM::Vision::FRAME_RATE, true);
        _nextCommand = ((stand_Pos - self.Pos()).unit()*velocityMod).rotate(-self.Dir());
        break;
    default:
        break;
    }
}

CPlayerCommand* Casillas::execute(const CVisionModule *pVision){
    if(_state == NOZEROSAVE || _state == ZEROSAVE) return CmdFactory::Instance()->newCommand(CPlayerSpeedV2(task().executor, _nextCommand.x(), _nextCommand.y(), (pVision->ball().Pos() - pVision->ourPlayer(task().executor).Pos()).dir(), true, 3));
    else if(subTask()) return subTask()->execute(pVision);
    return nullptr;
}

bool Casillas::compute_1d(double distance, double V0, double acc, double dec, double maxSpeed, double& nextspeed, double& expectedTime,  double delta_T, bool is_X){
    // if maxtime is bigger than 0, the totaltime should be equal to the maxtime, otherwise there is no constraint
    if(distance < 0){
        compute_1d(-distance, -V0, acc, dec, maxSpeed, nextspeed, expectedTime, delta_T, is_X);
        nextspeed = -nextspeed;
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
            return true;
        }
        if(distance >= ((maxSpeed*maxSpeed - V0*V0)/(2.0*acc) + maxSpeed*maxSpeed/(2.0*dec))){
            nextspeed = fmin(V0 + acc * delta_T, maxSpeed);
            expectedTime += (maxSpeed - V0)/acc + maxSpeed / dec + (distance - maxSpeed*maxSpeed/(2*dec) - (maxSpeed*maxSpeed-V0*V0)/(2*acc))/maxSpeed;
            return true;
        }
        else{
            double vtemp = sqrt((distance + V0*V0/(2.0*acc))/(1/(2.0*acc)+1/(2.0*dec)));
            nextspeed = fmin(vtemp, V0 + acc * delta_T);
            nextspeed = fmin(maxSpeed, nextspeed);
            expectedTime += (vtemp - V0)/acc + vtemp/dec;
            return true;
        }
    }
}
