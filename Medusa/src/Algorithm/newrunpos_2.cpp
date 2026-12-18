#include "newrunpos_2.h"
#include "staticparams.h"
#include "GDebugEngine.h"
#include "ShootRangeList.h"
#include "math.h"
#include "WorldModel.h"
#include "SkillUtils.h"
#include "parammanager.h"

namespace {
bool OTHERPOS_DEBUG = false;
const int ATTACK_AREA_NUM = 4;
const int ATTACK_FAN_NUM = 5;
const int WRONG_RUNPOS_CHANGE_BUFFER = 20;
CGeoRectangle MIDDLE_LEFT_AREA(0, - PARAM::Field::PITCH_WIDTH / 2, PARAM::Field::PITCH_LENGTH / 4, 0);
CGeoRectangle MIDDLE_RIGHT_AREA(0, 0, PARAM::Field::PITCH_LENGTH / 4, PARAM::Field::PITCH_WIDTH / 2);
CGeoRectangle FRONT_LEFT_AREA(PARAM::Field::PITCH_LENGTH / 4, - PARAM::Field::PITCH_WIDTH / 2, PARAM::Field::PITCH_LENGTH / 2, 0);
CGeoRectangle FRONT_RIGHT_AREA(PARAM::Field::PITCH_LENGTH / 4, 0, PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::PITCH_WIDTH / 2);
CGeoRectangle ATTACK_AREA[4] = {MIDDLE_LEFT_AREA, MIDDLE_RIGHT_AREA, FRONT_LEFT_AREA, FRONT_RIGHT_AREA};
CGeoFan Fan_0(CGeoPoint(0,0),1000,0,360);
CGeoFan Fan_1(CGeoPoint(0,0),2000,-90,0);
CGeoFan Fan_3(CGeoPoint(0,0),3000,0,90);
CGeoFan Fan_2(CGeoPoint(0,0),3000,-90,0);
CGeoFan Fan_4(CGeoPoint(0,0),3000,0,90);
CGeoFan Fan_Area[5] = {Fan_0,Fan_1,Fan_2,Fan_3,Fan_4};
//bool runPosIsValid[4] = {0,0,0,0};
NewrunPosProperties_2 areaRawPoint[4];
NewrunPosProperties_2 fanRawPoint[5][3];
int runPosCycle[2] = {0};
}

NewRunPos_2::NewRunPos_2() : _pVision(nullptr) {
    // initialize run pos
    ZSS::ZParamManager::instance()->loadParam(OTHERPOS_DEBUG, "Debug/OtherPos", false);
    for (int i = 0; i < 2;  ++i) {
        _runPos[i].pos = CGeoPoint((ATTACK_AREA[i]._point[0].x()+ ATTACK_AREA[i]._point[2].x())/2, (ATTACK_AREA[i]._point[0].y()+ ATTACK_AREA[i]._point[2].y())/2);
        _runPos[i].areaNum = i;
    }
    for (int i = 0;i < 2; ++i){

    }
}

bool NewRunPos_2::isInRangeOfPos(CGeoPoint& _pos1, CGeoPoint& _pos2, float threshold){
    if(_pos1.dist(_pos2) < threshold) return true;
    else return false;
}

bool NewRunPos_2::isInStripZone(CGeoPoint& testPos, CGeoPoint& _pos1, CGeoPoint& _pos2, float threshold){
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

void NewRunPos_2::generateNewZone(const CVisionModule* pVision, const CGeoPoint& avoidPos, const CGeoPoint& avoidPos2) {
    _pVision = pVision;
    _avoidPos = avoidPos;
    _avoidPos2 = avoidPos2;
    _ballPos = pVision->ball().Pos();
//    bool debug_show = true;
//    int is_us_left = (pVision->getSide());
    double pitch_length = PARAM::Field::PITCH_LENGTH;
    double R1 =pitch_length/7;
    double R2 =pVision->ball().X()<0?pitch_length/3:(pVision->ball().X()>pitch_length/12?pitch_length/4:pitch_length/4+(pitch_length/12-pVision->ball().X()));
    double R3 =pVision->ball().X()<0?pitch_length*7/12:(pVision->ball().X()>pitch_length/12?pitch_length/2:pitch_length/2+(pitch_length/12-pVision->ball().X()));
//    R1 = R1*1;
//    R2 = R2;
    double d_theta =  (CGeoPoint(PARAM::Field::PITCH_LENGTH / 4, 0) - CGeoPoint(0,pVision->ball().Y())).dir();
    CGeoPoint TestPoint = CGeoPoint(-1000,1000);
    double c_theta = pVision->ball().X()<0?0:(pVision->ball().X()/(PARAM::Field::PITCH_LENGTH / 2))*180*M_PI/180;
    if (c_theta*180/M_PI>90)c_theta=90*M_PI/180;
    d_theta = d_theta*180/M_PI;
    if (d_theta>45)d_theta =45;
    if (d_theta<-45)d_theta =-45;
    d_theta = d_theta*M_PI/180;
//    if(OTHERPOS_DEBUG){
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,1000), QString("d_theta: %1").arg(d_theta).toLatin1(), COLOR_ORANGE);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,1500), QString("oursideleft?: %1").arg(is_us_left).toLatin1(), COLOR_ORANGE);
//    }

    //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,2500), QString("here").toLatin1(), COLOR_ORANGE);
    Fan_0 = CGeoFan(_ballPos,R1,0,360);
    Fan_1 = CGeoFan(_ballPos,R2,-90+(d_theta-c_theta)*180/M_PI,(d_theta)*180/M_PI);
    Fan_2 = CGeoFan(_ballPos,R3,-45+(d_theta-c_theta)*180/M_PI,(d_theta)*180/M_PI);
    Fan_3 = CGeoFan(_ballPos,R2,(d_theta)*180/M_PI,90+(d_theta+c_theta)*180/M_PI);
    Fan_4 = CGeoFan(_ballPos,R3,(d_theta)*180/M_PI,45+(d_theta+c_theta)*180/M_PI);

    Fan_Area[0] = Fan_0;
    Fan_Area[1] = Fan_1;
    Fan_Area[2] = Fan_2;
    Fan_Area[3] = Fan_3;
    Fan_Area[4] = Fan_4;
    if(OTHERPOS_DEBUG){
        GDebugEngine::Instance()->gui_debug_arc(_ballPos, R1, 0,360);
        GDebugEngine::Instance()->gui_debug_arc(_ballPos, R2, -90+(d_theta-c_theta)*180/M_PI,180+2*c_theta*180/M_PI);
        CGeoPoint downside_1 = _ballPos + CVector(R2*cos(-M_PI/2+d_theta-c_theta),R2*sin(-M_PI/2+d_theta-c_theta));
        CGeoPoint upside_1 = _ballPos + CVector(R2*cos(M_PI/2+d_theta+c_theta),R2*sin(M_PI/2+d_theta+c_theta));
        GDebugEngine::Instance()->gui_debug_line(_ballPos, downside_1);
        GDebugEngine::Instance()->gui_debug_line(_ballPos, upside_1);
        GDebugEngine::Instance()->gui_debug_arc(_ballPos, R3, -45+(d_theta-c_theta)*180/M_PI,90+2*c_theta*180/M_PI);
        CGeoPoint downside_2 = _ballPos + CVector(R3*cos(-M_PI/4+d_theta-c_theta),R3*sin(-M_PI/4+d_theta-c_theta));
        CGeoPoint upside_2 = _ballPos + CVector(R3*cos(M_PI/4+d_theta+c_theta),R3*sin(M_PI/4+d_theta+c_theta));
        GDebugEngine::Instance()->gui_debug_line(_ballPos, downside_2);
        GDebugEngine::Instance()->gui_debug_line(_ballPos, upside_2);
    }
//    if(is_us_left==-1){
//        GDebugEngine::Instance()->gui_debug_arc(_ballPos, R1, 0,360);
//        GDebugEngine::Instance()->gui_debug_arc(_ballPos, R2, 90+(d_theta-c_theta)*180/M_PI,180+2*c_theta*180/M_PI);
//        CGeoPoint downside_1 = _ballPos + CVector(R2*cos(-M_PI/2+d_theta-c_theta),R2*sin(-M_PI/2+d_theta-c_theta));
//        CGeoPoint upside_1 = _ballPos + CVector(R2*cos(M_PI/2+d_theta+c_theta),R2*sin(M_PI/2+d_theta+c_theta));
//        GDebugEngine::Instance()->gui_debug_line(_ballPos, downside_1);
//        GDebugEngine::Instance()->gui_debug_line(_ballPos, upside_1);
//        GDebugEngine::Instance()->gui_debug_arc(_ballPos, R3, 135+(d_theta-c_theta)*180/M_PI,90+2*c_theta*180/M_PI);
//        CGeoPoint downside_2 = _ballPos + CVector(R3*cos(-M_PI/4+d_theta-c_theta),R3*sin(-M_PI/4+d_theta-c_theta));
//        CGeoPoint upside_2 = _ballPos + CVector(R3*cos(M_PI/4+d_theta+c_theta),R3*sin(M_PI/4+d_theta+c_theta));
//        GDebugEngine::Instance()->gui_debug_line(_ballPos, downside_2);
//        GDebugEngine::Instance()->gui_debug_line(_ballPos, upside_2);
//    }

    if (Fan_0.HasPoint(TestPoint)){
        GDebugEngine::Instance()->gui_debug_x(TestPoint,0);
    }
    if (Fan_1.HasPoint(TestPoint)&&!Fan_0.HasPoint(TestPoint) ){
        GDebugEngine::Instance()->gui_debug_x(TestPoint,1);
    }
    if (Fan_3.HasPoint(TestPoint)&&!Fan_0.HasPoint(TestPoint) ){
        GDebugEngine::Instance()->gui_debug_x(TestPoint,2);
    }
    if (Fan_2.HasPoint(TestPoint)&&!Fan_0.HasPoint(TestPoint)&&!Fan_1.HasPoint(TestPoint)&&!Fan_3.HasPoint(TestPoint) ){
        GDebugEngine::Instance()->gui_debug_x(TestPoint,3);
    }
    if (Fan_4.HasPoint(TestPoint)&&!Fan_0.HasPoint(TestPoint)&&!Fan_1.HasPoint(TestPoint)&&!Fan_3.HasPoint(TestPoint) ){
        GDebugEngine::Instance()->gui_debug_x(TestPoint,4);
    }
    //sample_Fan(100,10);
    std::vector<CGeoPoint> list;
    sample_Fan(250,10,list);
//    for(uint i=0;i<list.size();i++){
//        GDebugEngine::Instance()->gui_debug_x(list[i]);
//    }
    if(OTHERPOS_DEBUG)GDebugEngine::Instance()->gui_debug_points(list);
    //sample_Fan(100,10);

}

std::vector<CGeoPoint> NewRunPos_2::sample_Fan(double r_gap, double t_gap, std::vector<CGeoPoint>& sample_list){
    //std::vector<CGeoPoint> sample_list;
//    if(OTHERPOS_DEBUG)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,1200),QString("F_0: %1").arg(Fan_0.Center().x()).toLatin1(), COLOR_ORANGE);
    for(int i=0;i<5;i++){
//       int i = 1;
        double r_;
        if(i==0)r_=0;
        if(i==1||i==3)r_=Fan_Area->Radius();
        if(i==2||i==4)r_=Fan_Area->Radius();

//        else r_=Fan_Area[i-1].Radius();
        //cout<<Fan_0.Center()<<endl;
        for(double r=r_;r<Fan_Area[i].Radius();r+=r_gap){
            for(double t=Fan_Area[i].angle1();t<Fan_Area[i].angle2();t+=t_gap){
                //cout<<Fan_Area[i].Center()<<endl;
                CGeoPoint sample_point = Fan_Area[i].Center()+CVector(r*cos(t*M_PI/180),r*sin(t*M_PI/180));

                //GDebugEngine::Instance()->gui_debug_x(sample_point);
                sample_list.push_back(sample_point);
            }
        }

    }
    return sample_list;
}


std::vector<CGeoPoint> NewRunPos_2::sampling(int x, int y, int threshold_x, int threshold_y){
    std::vector<CGeoPoint> sample_list;
    int number = 1000;
    for(int i=0; i<number; i++){
        int rand_x = rand()%threshold_x + x + 1;
        int rand_y = rand()%(2 * y) - y;
        CGeoPoint rand_point(rand_x, rand_y);
        sample_list.push_back(rand_point);
    }

    return sample_list;
}

void NewRunPos_2::saoAction(const CVisionModule* pVision){
    int threshold_x = 400;
    int threshold_y = 300;
    int buffer = 500;
    std::vector<int> defender_list;
    CGeoPoint target_pos(0,0);
    for(int i = 1; i < PARAM::Field::MAX_PLAYER; i++){
        const PlayerVisionT& enemy = pVision->theirPlayer(i);
        if(!Utils::InTheirPenaltyArea(enemy.Pos(), 0) && Utils::InTheirPenaltyArea(enemy.Pos(), buffer)){
            defender_list.push_back(i);
        }
    }

//    for(std::vector<int>::iterator iter = defender_list.begin(); iter != defender_list.end(); ++iter){
//        target_pos.fill(target_pos.x() + pVision->theirPlayer(*iter).Pos().x(), target_pos.y() + pVision->theirPlayer(*iter).Pos().y());
//    }

//    target_pos.fill(target_pos.x()/defender_list.size(), target_pos.y()/defender_list.size());
    cout<<"size of defender_list:"<<defender_list.size()<<endl;
//    cout<<"x:"<<target_pos.x()<<"  y:"<<target_pos.y()<<endl;
//    _runPos[1].pos = target_pos;

    std::vector<CGeoPoint> search_list = sampling(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - buffer, PARAM::Field::PENALTY_AREA_WIDTH / 2 + buffer, threshold_x, threshold_y);
    int min_dist = 10000;
    CGeoPoint min_point;
    for(int i=0; i < search_list.size(); i++){
        int dist = 0;
        for(int j=0; j < defender_list.size(); j++){
            dist += search_list[i].dist(pVision->theirPlayer(defender_list[j]).Pos());
        }
        if(dist < min_dist){
            min_dist = dist;
            min_point = search_list[i];
        }
    }
    cout<<"min_point:"<<min_point.x()<<"   "<<min_point.y()<<endl;
    _runPos[1].pos = min_point;

    return;

}

void NewRunPos_2::generateRunPos_Fan(const CVisionModule* pVision, const CGeoPoint& avoidPos, const CGeoPoint& avoidPos2) {
    // 更新图像信息
    _pVision = pVision;
    _avoidPos = avoidPos;
    _avoidPos2 = avoidPos2;
    _ballPos = pVision->ball().Pos();

    CGeoPoint zero(0,0);




    generateNewZone(_pVision, _avoidPos, _avoidPos2);
    std::vector<CGeoPoint> list;
    sample_Fan(200,10,list);
    for (int i = 0; i < ATTACK_FAN_NUM; i++) {
        if (OTHERPOS_DEBUG) {
//            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[0], ATTACK_AREA[i]._point[1], COLOR_WHITE);
//            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[1], ATTACK_AREA[i]._point[2], COLOR_RED);
//            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[2], ATTACK_AREA[i]._point[3], COLOR_ORANGE);
//            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[3], ATTACK_AREA[i]._point[0], COLOR_YELLOW);
            //GDebugEngine::Instance()->gui_debug_arc(_avoidPos2, 1000, 0,90);
        }


        selectAreaBestPoint_Fan(list,i);

//        if (Utils::IsInField(_avoidPos) || Utils::IsInField(_avoidPos2)) {
//            if (Fan_Area[i].HasPoint(_avoidPos) || (Fan_Area[i].HasPoint(_avoidPos2) && _pos2Switch)) {
//                areaRawPoint[i].isValid = false;
//            }
//        }
    }

    judgeRunPosValid_Fan_New();
}

void NewRunPos_2::selectAreaBestPoint_Fan(std::vector<CGeoPoint>& sample_list,int areaNum){
    CGeoPoint bestCandidate(9999,9999);
    CGeoPoint secondCandidate(9999,9999);
    CGeoPoint thirdCandidate(9999,9999);
    float bestScore = -9999;
    float secondScore = -9999;
    float thirdScore = -9999;



    float avoidBuffer = 1200;
    float stripBuffer = 800;
    bool inStripZone = false;
    for(uint i=0;i<sample_list.size();i++){
            CGeoPoint candidate= sample_list[i];
            // 排除禁區

            if(areaNum==0){
                if(!Fan_Area[0].HasPoint(candidate)) continue;
//               qDebug()<<"areaNUM:"<<areaNum;
            }
            if(areaNum==1){

                if(!Fan_Area[1].HasPoint(candidate)) continue;
                if(Fan_Area[0].HasPoint(candidate)) continue;
//                qDebug()<<"areaNUM:"<<areaNum;
//                qDebug()<<"i:"<<i<<"candidate:"<<candidate.x()<<","<<candidate.y();


            }
            if(areaNum==3){


                if(!Fan_Area[3].HasPoint(candidate)) continue;
                if(Fan_Area[0].HasPoint(candidate)) continue;
//                qDebug()<<"areaNUM:"<<areaNum;
            }
            if(areaNum==2){
                if(!Fan_Area[2].HasPoint(candidate)) continue;
                if(Fan_Area[1].HasPoint(candidate)) continue;
                if(Fan_Area[3].HasPoint(candidate)) continue;
                if(Fan_Area[0].HasPoint(candidate)) continue;
//                qDebug()<<"areaNUM:"<<areaNum;
            }
            if(areaNum==4){
                if(!Fan_Area[4].HasPoint(candidate)) continue;
                if(Fan_Area[1].HasPoint(candidate)) continue;
                if(Fan_Area[3].HasPoint(candidate)) continue;
                if(Fan_Area[0].HasPoint(candidate)) continue;
//                qDebug()<<"areaNUM:"<<areaNum;
            }
//            qDebug()<<"i:"<<i;




            if(Utils::InTheirPenaltyArea(candidate, 180))
                continue;
            //排除过于边界的点
            if(!Utils::IsInField(candidate, 380))
                continue;

            if(isInRangeOfPos(candidate, _avoidPos, avoidBuffer) || isInRangeOfPos(candidate, _avoidPos2, avoidBuffer))
                continue;

            if( (candidate - _ballPos).mod()<=500)
                continue;

            CGeoSegment PassLine(_avoidPos,_avoidPos2);
            if(PassLine.dist2Point(candidate)<300)
                continue;

            if(candidate.x()==3440)
                continue;

            std::vector<CGeoPoint> pointList;
            pointList.push_back(_avoidPos);
            pointList.push_back(_avoidPos2);
            pointList.push_back(_ballPos);

            for(int i = 0; i < pointList.size(); i++ ){
//                if(pointList[i].dist(pointList[(i + 1) % pointList.size()]) < 300) continue;
                if(isInStripZone(candidate, pointList[i], pointList[(i + 1) % pointList.size()], stripBuffer)){
                    inStripZone = true;
                    break;
                }
            }
            if(inStripZone)
            {
                inStripZone = false;
                continue;
            }

            std::vector<float> posScores = evaluateFunc(_pVision,candidate);
            float score = posScores.front();
            if(score > bestScore) {
                bestScore = score;
                bestCandidate = candidate;
            }
            else if(score > secondScore){
                secondScore = score;
                secondCandidate = candidate;
            }
            else if(score > thirdScore){
                thirdScore = score;
                thirdCandidate = candidate;
            }

    }
    if(bestCandidate.x()<9000 && secondCandidate.x()<9000 && thirdCandidate.x()<9000){
        areaRawPoint[areaNum].pos     = bestCandidate;
        areaRawPoint[areaNum].areaNum = areaNum;
        areaRawPoint[areaNum].score   = bestScore;
        areaRawPoint[areaNum].isValid = true;

        fanRawPoint[areaNum][0].pos = bestCandidate;
        fanRawPoint[areaNum][1].pos = secondCandidate;
        fanRawPoint[areaNum][2].pos = thirdCandidate;

        fanRawPoint[areaNum][0].score   = bestScore;
        fanRawPoint[areaNum][1].score   = secondScore;
        fanRawPoint[areaNum][2].score   = thirdScore;

        for(int i=0;i<5;i++){
            fanRawPoint[areaNum][i].areaNum = areaNum;
            fanRawPoint[areaNum][i].areaIndex = i;
            fanRawPoint[areaNum][i].isValid = true;
        }
    }

//
//    _runPos[1] = fanRawPoint[areaNum][1];
//    if(areaNum==1){
//        qDebug()<<"Best:"<<fanRawPoint[areaNum][0].pos.x()<<","<<fanRawPoint[areaNum][0].pos.y();
//        qDebug()<<"runpos:"<<_runPos[1].pos.x();


//    }



//    fanRawPoint[areaNum][0].numofpoints = 0;
//    fanRawPoint[areaNum][1].numofpoints = 0;
//    fanRawPoint[areaNum][2].numofpoints = 0;
}

void NewRunPos_2::generateRunPos(const CVisionModule* pVision, const CGeoPoint& avoidPos, const CGeoPoint& avoidPos2) {
    // 更新图像信息
    _pVision = pVision;
    _avoidPos = avoidPos;
    _avoidPos2 = avoidPos2;
    _ballPos = pVision->ball().Pos();

    if (_saoSwitch){
            saoAction(_pVision);
            return;
    }

    generateBroad();

    for (int i = 0; i < ATTACK_AREA_NUM; i++) {
        if (OTHERPOS_DEBUG) {
//            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[0], ATTACK_AREA[i]._point[1], COLOR_WHITE);
//            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[1], ATTACK_AREA[i]._point[2], COLOR_RED);
//            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[2], ATTACK_AREA[i]._point[3], COLOR_ORANGE);
//            GDebugEngine::Instance()->gui_debug_line(ATTACK_AREA[i]._point[3], ATTACK_AREA[i]._point[0], COLOR_YELLOW);
            GDebugEngine::Instance()->gui_debug_arc(_avoidPos2, 1000, 0,90);
        }

        selectAreaBestPoint(i);

        if (Utils::IsInField(_avoidPos) || Utils::IsInField(_avoidPos2)) {
            if (ATTACK_AREA[i].HasPoint(_avoidPos) || (ATTACK_AREA[i].HasPoint(_avoidPos2) && _pos2Switch)) {
                areaRawPoint[i].isValid = false;
            }
        }
    }
    judgeRunPosValid_Fan_New();
}

void NewRunPos_2::generateBroad() {
    const MobileVisionT& ball = _pVision->ball();
    float bx = ball.X(), by = ball.Y();
    if (ball.X() > 0) {
        MIDDLE_LEFT_AREA = CGeoRectangle((bx > PARAM::Field::PITCH_LENGTH / 4 ? bx - PARAM::Field::PITCH_LENGTH / 4 : 0), (by > 0 ? - PARAM::Field::PITCH_WIDTH / 2 + by / 2 : - PARAM::Field::PITCH_WIDTH / 2), (bx > PARAM::Field::PITCH_LENGTH / 4 ? PARAM::Field::PITCH_LENGTH / 8 + bx / 2 : PARAM::Field::PITCH_LENGTH / 4), by / 2);
        MIDDLE_RIGHT_AREA = CGeoRectangle((bx > PARAM::Field::PITCH_LENGTH / 4 ? bx - PARAM::Field::PITCH_LENGTH / 4 : 0), by / 2, (bx > PARAM::Field::PITCH_LENGTH / 4 ? PARAM::Field::PITCH_LENGTH / 8 + bx / 2 : PARAM::Field::PITCH_LENGTH / 4), (by < 0 ?  PARAM::Field::PITCH_WIDTH / 2 + by / 2 : PARAM::Field::PITCH_WIDTH / 2));
        FRONT_LEFT_AREA = CGeoRectangle((bx > PARAM::Field::PITCH_LENGTH / 4 ? PARAM::Field::PITCH_LENGTH / 8 + bx / 2 : PARAM::Field::PITCH_LENGTH / 4), (by > 0 ? - PARAM::Field::PITCH_WIDTH / 2 + by / 2 : - PARAM::Field::PITCH_WIDTH / 2), PARAM::Field::PITCH_LENGTH / 2, by / 2);
        FRONT_RIGHT_AREA = CGeoRectangle((bx > PARAM::Field::PITCH_LENGTH / 4 ? PARAM::Field::PITCH_LENGTH / 8 + bx / 2 : PARAM::Field::PITCH_LENGTH / 4), by / 2, PARAM::Field::PITCH_LENGTH / 2, (by < 0 ? PARAM::Field::PITCH_WIDTH / 2 + by / 2 : PARAM::Field::PITCH_WIDTH / 2));
//        FRONT_LEFT_AREA = CGeoRectangle((bx > PARAM::Field::PITCH_LENGTH / 4 ? PARAM::Field::PITCH_LENGTH / 8 + bx / 2 : PARAM::Field::PITCH_LENGTH / 4), - PARAM::Field::PITCH_WIDTH / 2, PARAM::Field::PITCH_LENGTH / 2,  by / 2);
//        FRONT_RIGHT_AREA = CGeoRectangle((bx > PARAM::Field::PITCH_LENGTH / 4 ? PARAM::Field::PITCH_LENGTH / 8 + bx / 2 : PARAM::Field::PITCH_LENGTH / 4), by / 2, PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::PITCH_WIDTH / 2);
    } else {
        MIDDLE_LEFT_AREA = CGeoRectangle(0, - PARAM::Field::PITCH_WIDTH / 2, PARAM::Field::PITCH_LENGTH / 4, 0);
        MIDDLE_RIGHT_AREA = CGeoRectangle(0, 0, PARAM::Field::PITCH_LENGTH / 4, PARAM::Field::PITCH_WIDTH / 2);
        FRONT_LEFT_AREA = CGeoRectangle(PARAM::Field::PITCH_LENGTH / 4, - PARAM::Field::PITCH_WIDTH / 2, PARAM::Field::PITCH_LENGTH / 2, 0);
        FRONT_RIGHT_AREA = CGeoRectangle(PARAM::Field::PITCH_LENGTH / 4, 0, PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::PITCH_WIDTH / 2);
    }
    ATTACK_AREA [0] = MIDDLE_LEFT_AREA;
    ATTACK_AREA [1] = MIDDLE_RIGHT_AREA;
    ATTACK_AREA [2] = FRONT_LEFT_AREA;
    ATTACK_AREA [3] = FRONT_RIGHT_AREA;
}

void NewRunPos_2::selectAreaBestPoint(int areaNum) {
    CGeoPoint bestCandidate(9999,9999);
    CGeoPoint secondCandidate(9999,9999);
    CGeoPoint thirdCandidate(9999,9999);
    float bestScore = -9999;
    float secondScore = -9999;
    float thirdScore = -9999;
    float avoidBuffer = 1000;
    float stripBuffer = 1000;
    bool inStripZone = false;
    for (float bx = ATTACK_AREA[areaNum]._point[0].x() + 1; bx < ATTACK_AREA[areaNum]._point[2].x(); bx += 100) {
        for (float by = ATTACK_AREA[areaNum]._point[0].y() + 1; by < ATTACK_AREA[areaNum]._point[2].y(); by += 100) {
            CGeoPoint candidate(bx, by);
            // 排除禁區

            if(Utils::InTheirPenaltyArea(candidate, 500))
                continue;
            //排除过于边界的点
            if(!Utils::IsInField(candidate, 280))
                continue;

            if(isInRangeOfPos(candidate, _avoidPos, avoidBuffer) || isInRangeOfPos(candidate, _avoidPos2, avoidBuffer))
                continue;
            if( (candidate - _avoidPos).mod()<=1500 || (candidate - _avoidPos).mod()<=1500)
                continue;




            std::vector<CGeoPoint> pointList;
            pointList.push_back(_avoidPos);
            pointList.push_back(_avoidPos2);
            pointList.push_back(_ballPos);

            for(int i = 0; i < pointList.size(); i++ ){
                if(pointList[i].dist(pointList[(i + 1) % pointList.size()]) < 300) continue;
                if(isInStripZone(candidate, pointList[i], pointList[(i + 1) % pointList.size()], stripBuffer)){
                    inStripZone = true;
                    break;
                }
            }
            if(inStripZone) 
            {
                inStripZone = false;
                continue;
            }

            std::vector<float> posScores = evaluateFunc(_pVision,candidate);
            float score = posScores.front();
            if(score > bestScore) {
                bestScore = score;
                bestCandidate = candidate;
            }
            else if(score > secondScore){
                secondScore = score;
                secondCandidate = candidate;
            }
            else if(score > thirdScore){
                thirdScore = score;
                thirdCandidate = candidate;
            }
        }
    }
    areaRawPoint[areaNum].pos     = bestCandidate;
    areaRawPoint[areaNum].areaNum = areaNum;
    areaRawPoint[areaNum].score   = bestScore;
    areaRawPoint[areaNum].isValid = true;

    if(bestCandidate.x()<9000){
        fanRawPoint[areaNum][0].pos = bestCandidate;
        fanRawPoint[areaNum][1].pos = secondCandidate;
        fanRawPoint[areaNum][2].pos = thirdCandidate;

        fanRawPoint[areaNum][0].areaNum = areaNum;
        fanRawPoint[areaNum][1].areaNum = areaNum;
        fanRawPoint[areaNum][2].areaNum = areaNum;

        fanRawPoint[areaNum][0].score   = bestScore;
        fanRawPoint[areaNum][1].score   = secondScore;
        fanRawPoint[areaNum][2].score   = thirdScore;

        fanRawPoint[areaNum][0].isValid = true;
        fanRawPoint[areaNum][1].isValid = true;
        fanRawPoint[areaNum][2].isValid = true;

    }


}

std::vector<float> NewRunPos_2::evaluateFunc(const CVisionModule* pVision, const CGeoPoint& candidate) {
    // 1.与对方球门的距离
    CGeoPoint goal = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
    float distToGoal = (candidate - goal).mod() > NEW_RUNPOS_PARAM_2::maxDistToGoal ? NEW_RUNPOS_PARAM_2::maxDistToGoal : (candidate - goal).mod();

    // 2.射门有效角度
    float shootAngle = 0;
    CShootRangeList shootRangeList(pVision, 0, candidate);
    const CValueRangeList& shootRange = shootRangeList.getShootRange();
    if (shootRange.size() > 0) {
        auto bestRange = shootRange.getMaxRangeWidth();
        if (bestRange && bestRange->getWidth() > PARAM::Field::BALL_SIZE + 50) {	// 要求射门空档足够大
            shootAngle = bestRange->getWidth() > NEW_RUNPOS_PARAM_2::maxShootAngle ? NEW_RUNPOS_PARAM_2::maxShootAngle : bestRange->getWidth();
        }
    }

    // 3.与球的距离
    const MobileVisionT& ball = pVision->ball();
    float distToBall = (candidate - ball.Pos()).mod() > NEW_RUNPOS_PARAM_2::maxDistToBall ? NEW_RUNPOS_PARAM_2::maxDistToBall : (candidate - ball.Pos()).mod();

    // 4.Angle to Goal
    CVector v2 = goal - candidate;
//            float angle2Goal = fabs(fabs(Utils::Normalize(v2.dir())) - PARAM::Math::PI / 4) > RUNPOS_PARAM::maxAngle2Goal ? RUNPOS_PARAM::maxAngle2Goal : fabs(fabs(Utils::Normalize(v2.dir())) - PARAM::Math::PI  / 4);
    float angle2Goal = 0;
    if (fabs(fabs(Utils::Normalize(v2.dir())) - PARAM::Math::PI / 4) < PARAM::Math::PI / 12) {
        angle2Goal = PARAM::Math::PI / 12;
    } else {
        angle2Goal = fabs(fabs(Utils::Normalize(v2.dir())) - PARAM::Math::PI / 4);
    }

    // 5.Dist to enemy
    float dist2Enemy = NEW_RUNPOS_PARAM_2::maxDist2Enemy;
    std::vector<int> enemyNumVec;
    int num = WorldModel::Instance()->getEnemyAmountInArea(candidate, NEW_RUNPOS_PARAM_2::maxDist2Enemy, enemyNumVec);
    for (int i = 0; i < num; i++) {
//        dist2Enemy += (RUNPOS_PARAM::maxDist2Enemy - candidate.dist(pVision->theirPlayer(enemyNumVec.at(i)).Pos()));
        if (dist2Enemy > candidate.dist(pVision->theirPlayer(enemyNumVec.at(i)).Pos())) {
            dist2Enemy = candidate.dist(pVision->theirPlayer(enemyNumVec.at(i)).Pos());
        }
    }
//    qDebug() << "FUCK DIST IS" << dist2Enemy;

    // 6. predict their guard
    float guardMinTime = 9999;
    CGeoPoint p1(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), p2(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
    CGeoSegment shootLine1(candidate, p1), shootLine2(candidate, p2);
    CGeoPoint p = WorldModel::Instance()->penaltyIntersection(shootLine1),
              q = WorldModel::Instance()->penaltyIntersection(shootLine2);
    WorldModel::Instance()->normalizeCoordinate(p);
    WorldModel::Instance()->normalizeCoordinate(q);
    for(int i = 1; i < PARAM::Field::MAX_PLAYER; i++) {
        const PlayerVisionT& enemy = pVision->theirPlayer(i);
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


    //7. sector behind enemy
//    static const float maxDist = 300;
//    static const float maxDir = PARAM::Math::PI / 180 * 10;
    float sectorScore;
    float candiDir = NEW_RUNPOS_PARAM_2::maxSectorDir;
    float candiDist = NEW_RUNPOS_PARAM_2::maxSectorDist;
//    float candiDir = (candidate - ball.Pos()).dir();
//    float candiDist = candidate.dist(ball.Pos());
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(pVision->theirPlayer(i).Valid()) {
            const PlayerVisionT& enemy = pVision->theirPlayer(i);
            float baseDir = (enemy.Pos() - ball.Pos()).dir();
            float baseDist = enemy.Pos().dist(ball.Pos());
//            if (fabs(Utils::Normalize(candiDir - baseDir)) < RUNPOS_PARAM::maxSectorDir && candiDist > baseDist) {
//                candiDir = fabs(Utils::Normalize(candiDir - baseDir));
//                candiDist = (candiDist - baseDist) > RUNPOS_PARAM::maxSectorDist ? RUNPOS_PARAM::maxSectorDist : candiDist - baseDist;
//            }
            if (fabs(Utils::Normalize((candidate - ball.Pos()).dir() - baseDir)) < NEW_RUNPOS_PARAM_2::maxSectorDir && candidate.dist(ball.Pos()) > baseDist) {
                candiDir = std::min(fabs(Utils::Normalize((candidate - ball.Pos()).dir() - baseDir)), double(candiDir));
                candiDist = std::min(candidate.dist(ball.Pos()), double(candiDist));
            }
        }
    }
    //8. Min dist to our car
    float MinDistToOurCar = 9999;
    for (int i=0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(pVision->ourPlayer(i).Valid())
        {

            if(pVision->ourPlayer(i).Pos().dist(candidate)<MinDistToOurCar)
                MinDistToOurCar = pVision->ourPlayer(i).Pos().dist(candidate);
        }
    }
    //9. Pass line dist
    float PassLineDist = 9999;

    CGeoSegment BallLine(pVision->ball().Pos(), _avoidPos2);


    float dist = std::min(BallLine.dist2Point(candidate), 1000.0);
    if(dist < PassLineDist)
         PassLineDist = dist;

    CVector shoot_dis = candidate - CGeoPoint(PARAM::Field::PITCH_LENGTH/2,0);
    double shoot_length = PARAM::Field::PITCH_LENGTH/2 - candidate.x();
    double shoot_dir_sin = abs(shoot_length)/(shoot_dis.mod());


    // 归一化处理
    distToGoal = 1 - distToGoal/NEW_RUNPOS_PARAM_2::maxDistToGoal;
    shootAngle = shootAngle/NEW_RUNPOS_PARAM_2::maxShootAngle;
    distToBall = distToBall/NEW_RUNPOS_PARAM_2::maxDistToBall;
    angle2Goal = 1 - angle2Goal / NEW_RUNPOS_PARAM_2::maxAngle2Goal;
    MinDistToOurCar = MinDistToOurCar >NEW_RUNPOS_PARAM_2::maxDist2Us?1:MinDistToOurCar/NEW_RUNPOS_PARAM_2::maxDist2Us;
    dist2Enemy = dist2Enemy > NEW_RUNPOS_PARAM_2::maxDist2Enemy ? 1 : dist2Enemy / NEW_RUNPOS_PARAM_2::maxDist2Enemy;
    guardMinTime = guardMinTime > 999 ? 0 : guardMinTime > NEW_RUNPOS_PARAM_2::maxGuardTime ? 1.0 : guardMinTime / NEW_RUNPOS_PARAM_2::maxGuardTime;
    sectorScore = candiDir / NEW_RUNPOS_PARAM_2::maxSectorDir * 0.3f + candiDist / NEW_RUNPOS_PARAM_2::maxSectorDist * 0.7f;
    PassLineDist = PassLineDist > 300 ? 1 : PassLineDist / 300;
    // 计算得分
    std::vector<float> scores;
    float totalweight = (NEW_RUNPOS_PARAM_2::weight1  +
                         NEW_RUNPOS_PARAM_2::weight2  +
                         NEW_RUNPOS_PARAM_2::weight3  +
                         NEW_RUNPOS_PARAM_2::weight4  +
                         NEW_RUNPOS_PARAM_2::weight5  +
                         NEW_RUNPOS_PARAM_2::weight6  +
                         NEW_RUNPOS_PARAM_2::weight7  +
                         NEW_RUNPOS_PARAM_2::weight8 );
    scores.push_back( NEW_RUNPOS_PARAM_2::weight1 * distToGoal +
                     NEW_RUNPOS_PARAM_2::weight2 * shootAngle +
                     NEW_RUNPOS_PARAM_2::weight3 * distToBall +
                     NEW_RUNPOS_PARAM_2::weight4 * angle2Goal +
                     NEW_RUNPOS_PARAM_2::weight5 * dist2Enemy +
                     NEW_RUNPOS_PARAM_2::weight6 * guardMinTime +
                     NEW_RUNPOS_PARAM_2::weight7 * sectorScore +
                     NEW_RUNPOS_PARAM_2::weight8 * MinDistToOurCar+
                     NEW_RUNPOS_PARAM_2::weight9 * PassLineDist+
                     NEW_RUNPOS_PARAM_2::weight10 * shoot_dir_sin);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight1 * distToGoal);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight2 * shootAngle);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight3 * distToBall);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight4 * angle2Goal);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight5 * dist2Enemy);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight6 * guardMinTime);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight7 * sectorScore);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight8 * MinDistToOurCar);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight9 * PassLineDist);
    scores.push_back(NEW_RUNPOS_PARAM_2::weight10 * shoot_dir_sin);
    return scores;
}

bool NewRunPos_2::attack_Fieldsense(const CVisionModule* pVision){
    double sum = 0;
    int enmnum = pVision->getTheirValidNum();
    for(int i = 1; i < PARAM::Field::MAX_PLAYER; i++)
    {
        const PlayerVisionT& enemy = pVision->theirPlayer(i);
        if(enemy.X()<=0 && enemy.X()>=-5999 && Utils::PlayerNumValid(i)) sum++;
    }
    if(OTHERPOS_DEBUG){
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000,2000), QString("sumenm: %1").arg(sum).toLatin1(), COLOR_ORANGE);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000,2500), QString("allenm: %1").arg(enmnum).toLatin1(), COLOR_ORANGE);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3000,3000), QString("rate: %1").arg(sum/(enmnum-sum)).toLatin1(), COLOR_ORANGE);
    }

    if(sum/(enmnum-sum)>=1) return false;//our_attack == true
    return true;

}

void NewRunPos_2::judgeRunPosValid_Fan_New(){
    bool attack = attack_Fieldsense(_pVision);
    double valid_buff0 = 200;
    double valid_buff1 = 300;
    double valid_buff2 = 400;
    //attack = 0;
//    if(OTHERPOS_DEBUG)GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3000,2000), QString("attack?: %1").arg(attack).toLatin1(), COLOR_ORANGE);
    std::vector<NewrunPosProperties_2> temp_List;
    attack = false;
    if (attack){
        for(int area_index=0; area_index<2; area_index++){
            for(int i=0;i<3;i++){
                temp_List.push_back(fanRawPoint[area_index][i]);
            }
        }
        for(int j =0;j<6;j++){
            _runPos[j].isValid = false;
            double max = 0;
            int max_n = 0;
            for(int k=0;k<9;k++){
                if(temp_List[k].score>max){
                    max = temp_List[k].score;
                    max_n = k;
                }
            }
            if(j>0){
                double min_dist = 0;
                int min_index = 0;
                for(int k = 0; k<j-1;k++)
                {
                   if((temp_List[k].pos - temp_List[max_n].pos).mod()<=min_dist){
                        min_dist = (temp_List[k].pos - temp_List[max_n].pos).mod();
                        min_index = max_n;
                   }
                }
                switch(temp_List[min_index].areaNum){
                    case 0: {
                            if(min_dist > valid_buff0)_runPos[j].isValid = true;
                            break;
                            }
                    case 1: {
                            if(min_dist > valid_buff1)_runPos[j].isValid = true;
                            break;
                            }
                    case 2: {
                            if(min_dist > valid_buff2)_runPos[j].isValid = true;
                            break;
                            }
                }

            _runPos[0].isValid = true;
            }
            if(_runPos[j].isValid){
                _runPos[j] = temp_List[max_n];
            }


            NewrunPosProperties_2 temp = temp_List.back();

            temp_List.back() = temp_List[max_n];
            temp_List[max_n] = temp;
            temp_List.pop_back();
        }
    }
    else{
        for (int i=0;i<3;i++){
            for(int j=0;j<3;j++){
                fanRawPoint[i][j].isValid = true;
                if(!Utils::IsInField(fanRawPoint[i][j].pos, 280))
                    fanRawPoint[i][j].isValid = false;
            }
        }
        int k=0;
        for (int i=0;i<3;i++){
            for(int j=0;j<3;j++){
                if(k>=7)break;
                if(fanRawPoint[j][i].isValid==true){
                    _runPos[k]=fanRawPoint[j][i];
                    k++;
                }

            }
        }
        for(int area_index=0; area_index<5; area_index++){
            for(int i=0;i<3;i++){
                temp_List.push_back(fanRawPoint[area_index][i]);
            }
        }

        for(int area_index=0; area_index<5; area_index++){
            for(int i=0;i<3;i++){
                if(fanRawPoint[area_index][i].pos.x()<9000){
                    std::vector<int> enemyNumVec;
                    if (area_index==1 or area_index==2)
                    {
                        int num = WorldModel::Instance()->getEnemyAmountInArea(fanRawPoint[area_index][i].pos, NEW_RUNPOS_PARAM_2::maxDist2Enemy, enemyNumVec);
                        int num2 = WorldModel::Instance()->getEnemyAmountInArea(fanRawPoint[area_index+2][i].pos, NEW_RUNPOS_PARAM_2::maxDist2Enemy, enemyNumVec);
                        if(num2<num)
                            _runPos[area_index] = fanRawPoint[area_index+2][i];
                        else
                            _runPos[area_index] = fanRawPoint[area_index][i];

                    }
                    else if(area_index==3 or area_index==4)
                    {
                        int num = WorldModel::Instance()->getEnemyAmountInArea(fanRawPoint[area_index-2][i].pos, NEW_RUNPOS_PARAM_2::maxDist2Enemy, enemyNumVec);
                        int num2 = WorldModel::Instance()->getEnemyAmountInArea(fanRawPoint[area_index][i].pos, NEW_RUNPOS_PARAM_2::maxDist2Enemy, enemyNumVec);
                        if(num2<num)
                            _runPos[area_index] = fanRawPoint[area_index-2][i];
                        else
                            _runPos[area_index] = fanRawPoint[area_index][i];
                    }
                    else

                        _runPos[area_index] = fanRawPoint[area_index][i];
                    break;
                }


            }
        }

//        for(int i=0; i<6; i++){
//            if(i==0)_runPos[i] = temp_List.back();
//            if(i>0){
////
////                while(temp_List.back().pos.x()>9000){
////                    temp_List.pop_back();

////                }
//                while(temp_List.back().pos.dist(_runPos[i-1].pos)<valid_buff0){
//                    temp_List.pop_back();
//                }
//                _runPos[i] =temp_List.back();

//            }
//        }
//        _runPos[0] = fanRawPoint[1][0];
//        _runPos[1] = fanRawPoint[2][0];
//        _runPos[2] = fanRawPoint[3][0];
//        _runPos[3] = fanRawPoint[4][0];

    }
//    for(int i = 0; i < 8; i++) {
//        std::vector <int> ourNumVec;
//        _runPos[i].isValid = false;
//        for (int j = 0; j < 3;j++){
//            int num = WorldModel::Instance()->getOurAmountInArea(Fan_Area[j].Center(),Fan_Area[j].Radius(), ourNumVec);
////            if (Fan_Area[j].HasPoint(_runPos[i].pos) && !Fan_Area[j].HasPoint(_avoidPos) && (!(Fan_Area[j].HasPoint(_avoidPos2) && _pos2Switch ))) {

////        }

//    }


//    }
}

void NewRunPos_2::judgeRunPosValid_Fan(){
    for(int i = 0; i < 8; i++) {
        std::vector <int> ourNumVec;
        _runPos[i].isValid = false;
        for (int j = 0; j < 3; j++) {
            int num = WorldModel::Instance()->getOurAmountInArea(Fan_Area[j].Center(),Fan_Area[j].Radius(), ourNumVec);
//            qDebug() << "areaNum:" << j << "ourCarNum:" << num;
            if (Fan_Area[j].HasPoint(_runPos[i].pos) && /*num <= 1 &&*/ !Fan_Area[j].HasPoint(_avoidPos) && (!(Fan_Area[j].HasPoint(_avoidPos2) && _pos2Switch ))) {
                _runPos[i].isValid = true;
                _runPos[i].areaNum = j;
                areaRawPoint[j].isValid = false;
                break;
            }
            if (num > 1) {
                areaRawPoint[j].isValid = false;
            }
        }
    }

    for (int i=0;i<3;i++){
        for(int j=0;j<3;j++){
            fanRawPoint[i][j].isValid = true;
            if(!Utils::IsInField(fanRawPoint[i][j].pos, 280))
                fanRawPoint[i][j].isValid = false;


        }
    }


    if (_runPos[0].areaNum == _runPos[1].areaNum) {
        if (_pVision->getCycle() - runPosCycle[0] > WRONG_RUNPOS_CHANGE_BUFFER) {
            _runPos[0].isValid = false;
            runPosCycle[0] = _pVision->getCycle();
        }
    }

    for (int m = 0; m < 8; m++) {
        if (_runPos[m].isValid) {
            std::vector<float> realRunPosScores;
            realRunPosScores = evaluateFunc(_pVision, _runPos[m].pos);
           // if (realRunPosScores.front() + 10 < areaRawPoint[_runPos[m].areaNum].score) {
           // if(m == 1)
//           GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1800) , QString("new pos!!!").toLatin1(), COLOR_ORANGE);
            _runPos[m] = areaRawPoint[_runPos[m].areaNum];
           // }
            continue;
        }
        for (int n = 0; n < 3; n++) {

            if (areaRawPoint[n].isValid) {
//                if(m == 1) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-2000) , QString("new pos2!!!").toLatin1(), COLOR_ORANGE);
//                if(m == 1 && areaRawPoint[n].pos.x() == 9999) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-2200) , QString("99999   %1  %2 %3 %4 %5!!!").arg(n).arg(ATTACK_AREA[n]._point[0].x()).arg(ATTACK_AREA[n]._point[0].y()).arg(ATTACK_AREA[n]._point[1].x()).arg(ATTACK_AREA[n]._point[1].y()).toLatin1(), COLOR_ORANGE);

                _runPos[m] = areaRawPoint[n];
                break;
            }
        }
    }
    int k=0;
    for (int i=0;i<3;i++){
        for(int j=0;j<3;j++){
            if(k>=7)break;
            if(fanRawPoint[j][i].isValid==true){

                _runPos[k]=fanRawPoint[j][i];
                k++;
            }

        }
    }

}


void NewRunPos_2::judgeRunPosValid() {
    for(int i = 0; i < 2; i++) {
        std::vector <int> ourNumVec;
        _runPos[i].isValid = false;
        for (int j = 0; j < 4; j++) {
            int num = WorldModel::Instance()->getOurAmountInArea(ATTACK_AREA[j]._point[0].x(), ATTACK_AREA[j]._point[2].x(), ATTACK_AREA[j]._point[0].y(), ATTACK_AREA[j]._point[2].y(), ourNumVec);
//            qDebug() << "areaNum:" << j << "ourCarNum:" << num;
            if (ATTACK_AREA[j].HasPoint(_runPos[i].pos) && /*num <= 1 &&*/ !ATTACK_AREA[j].HasPoint(_avoidPos) && (!(ATTACK_AREA[j].HasPoint(_avoidPos2) && _pos2Switch ))) {
                _runPos[i].isValid = true;
                _runPos[i].areaNum = j;
                areaRawPoint[j].isValid = false;
                break;
            }
            if (num > 1) {
                areaRawPoint[j].isValid = false;
            }
        }
    }

    if (_runPos[0].areaNum == _runPos[1].areaNum) {
        if (_pVision->getCycle() - runPosCycle[0] > WRONG_RUNPOS_CHANGE_BUFFER) {
            _runPos[0].isValid = false;
            runPosCycle[0] = _pVision->getCycle();
        }
    }

    for (int m = 0; m < 2; m++) {
        if (_runPos[m].isValid) {
            std::vector<float> realRunPosScores;
            realRunPosScores = evaluateFunc(_pVision, _runPos[m].pos);
           // if (realRunPosScores.front() + 10 < areaRawPoint[_runPos[m].areaNum].score) {
           // if(m == 1)
//           GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-1800) , QString("new pos!!!").toLatin1(), COLOR_ORANGE);
            _runPos[m] = areaRawPoint[_runPos[m].areaNum];
           // }
            continue;
        }
        for (int n = 0; n < 4; n++) {

            if (areaRawPoint[n].isValid) {
//                if(m == 1) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-2000) , QString("new pos2!!!").toLatin1(), COLOR_ORANGE);
//                if(m == 1 && areaRawPoint[n].pos.x() == 9999) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2+200, PARAM::Field::PITCH_WIDTH/2-2200) , QString("99999   %1  %2 %3 %4 %5!!!").arg(n).arg(ATTACK_AREA[n]._point[0].x()).arg(ATTACK_AREA[n]._point[0].y()).arg(ATTACK_AREA[n]._point[1].x()).arg(ATTACK_AREA[n]._point[1].y()).toLatin1(), COLOR_ORANGE);

                _runPos[m] = areaRawPoint[n];
                break;
            }
        }
    }
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, -350), QString("raw:%1 %2 %3 %4").arg(areaRawPoint[0].isValid).arg(areaRawPoint[1].isValid).arg(areaRawPoint[2].isValid).arg(areaRawPoint[3].isValid).toLatin1(), COLOR_RED);
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, -330), QString("rawscore:%1 %2 %3 %4").arg(areaRawPoint[0].score).arg(areaRawPoint[1].score).arg(areaRawPoint[2].score).arg(areaRawPoint[3].score).toLatin1(), COLOR_RED);
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-500, -310), QString("realscore:%1 %2").arg(_runPos[0].score).arg(_runPos[1].score).toLatin1(), COLOR_RED);
//    GDebugEngine::Instance()->gui_debug_msg(_runPos[0].pos, QString("RUNPOS1").toLatin1(), COLOR_GREEN);
//    GDebugEngine::Instance()->gui_debug_msg(_runPos[1].pos, QString("RUNPOS2").toLatin1(), COLOR_GREEN);
////    GDebugEngine::Instance()->gui_debug_msg(_runPos[2].pos, QString("RUNPOS3").toLatin1(), COLOR_GREEN);
////    GDebugEngine::Instance()->gui_debug_msg(_runPos[3].pos, QString("RUNPOS4").toLatin1(), COLOR_GREEN);

//    GDebugEngine::Instance()->gui_debug_msg(areaRawPoint[0].pos, QString("POS1").toLatin1(), COLOR_PURPLE);
//    GDebugEngine::Instance()->gui_debug_msg(areaRawPoint[1].pos, QString("POS2").toLatin1(), COLOR_PURPLE);
//    GDebugEngine::Instance()->gui_debug_msg(areaRawPoint[2].pos, QString("POS3").toLatin1(), COLOR_PURPLE);
//    GDebugEngine::Instance()->gui_debug_msg(areaRawPoint[3].pos, QString("POS4").toLatin1(), COLOR_PURPLE);
}

//CGeoPoint RunPos::freeKickWaitPos() {
//    if (_avoidPos.x() > 0) {
//        if (_avoidPos.y() > 0)
//            return areaRawPoint[0].pos;
//        else return areaRawPoint[1].pos;
//    } else {
//        return CGeoPoint(0,0);
//    }
//}
