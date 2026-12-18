#include "zautoshootfit.h"
#include "visionmodule.h"
#include "globaldata.h"
#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <Eigen/Eigenvalues>
#include <thread>
#include "parammanager.h"
#include <QIODevice>
#include <QFile>
#include "zss_kickparam.pb.h"
#include "staticparams.h"
#include <thread>
#include "chipsolver.h"
#include "globaldata.h"
#include "maintain.h"
#include "debugengine.h"
#include <fstream>
#include <fmt/format.h>
namespace  {
    auto zpm = ZSS::ZParamManager::instance();
    //udpsend param
    bool send = false;
    bool sendAll = false;
    int team;
    int id;
    //test mode
    double send_power;
    //kick param
    bool flatparamtest;
    bool chipparamtest;
    bool isWaiting = true;
    bool isGettingVel = false;
    bool isGettingDist = false;
    double max_vel[3];
    int cycle_cnt = 0;
    int power;
    int kicker_team;
    bool mode;
    int i;
    int time_after_kick = 100;
    CGeoPoint chip_robot_pos;
    double vel = 0;
    bool online_fit = false;
    bool online_collect = false;
    int index_of_batch = 0;
}

CAutoShootFit::CAutoShootFit()
{
    zpm->loadParam(_isrun,"ZAutoFit/isrun",false);
    zpm->loadParam(flatparamtest, "ZAutoFit/flatparamtest", false);
    zpm->loadParam(chipparamtest, "ZAutoFit/chipparamtest", false);
    zpm->loadParam(send, "ZAutoFit/send", false);
    zpm->loadParam(sendAll, "ZAutoFit/sendAll", false);
    zpm->loadParam(team, "ZAutoFit/team", 0);
    zpm->loadParam(id, "ZAutoFit/id", 0);
    zpm->loadParam(online_fit, "ZAutoFit/online_fit", false);
    zpm->loadParam(online_collect, "ZAutoFit/online_collect", false);
    chip_oldvel = -1.0;
    my_maxvel = -1.0;
    my_oldid = -1;
    sendSocket.setSocketOption(QAbstractSocket::MulticastTtlOption, 1);
}

CAutoShootFit::~CAutoShootFit() {
    sendSocket.disconnectFromHost();
    receiveSocket.disconnectFromHost();
}

void CAutoShootFit::run() {
    if (flatparamtest && !chipparamtest) {
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,1000),QString("FlatPARAMTEST is running").toLatin1(),COLOR_RED,300,200);
        flatParamTest();
    }
    else if (chipparamtest && !flatparamtest) {
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,1000),QString("ChipPARAMTEST is running").toLatin1(),COLOR_RED,300,200);
        chipParamTest();
    }
    else if (flatparamtest && chipparamtest) {
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3000),QString("Flip222Chip").toLatin1(),COLOR_RED);
    }
    // if(true == online_collect){
    //     flatParamTest();
    //     chipParamTest();
    // }
}

void CAutoShootFit::reset() {
    isWaiting = true;
    isGettingVel = false;
    isGettingDist = false;
    // power = -1;
    cycle_cnt = 0;
    kicker_team = -1;
    i = -1;
    time_after_kick = 100;
    vel = 0;
}

void CAutoShootFit::flatParamTest() {
    //power才是那个分档的数，sendpower是那个7000的
    if(!isWaiting && GlobalData::instance()->robotInformation[kicker_team][i].flat) {
        isGettingVel = true;
        isWaiting = false;
        time_after_kick = 0;
    }
    if (isGettingVel) {
        if(time_after_kick > 4){
            if(GlobalData::instance()->maintain[0].ball->velocity.mod() > vel)
                vel = GlobalData::instance()->maintain[0].ball->velocity.mod();
            else{
                recordFlatData(i, power, send_power);
                reset();
            }
        }
        else{
            time_after_kick++;
        }
        // if(time_after_kick>6.1 and time_after_kick<11.9){
        //     vel += GlobalData::instance()->maintain[0].ball->velocity.mod();
        //     time_after_kick++;
        // }
        // else if(time_after_kick>11.1){
        //     vel = vel/5;
        //     recordFlatData(i, power, send_power);//send power:0-7000,power 0-127
        //     if(true == online_fit){
        //         BayesShootFit(i, vel, power,1);
        //     }
        //     reset();
        // }
        // else{
        //     time_after_kick++;
        // }
        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3000),QString("time_after_kick:%1").arg(time_after_kick).toLatin1(),COLOR_RED);
        // double vel = recordFlatData(i, power, send_power);
        // if (vel > 0) { reset(); }
    }
}

void CAutoShootFit::chipParamTest() {
    if (!isWaiting && GlobalData::instance()->robotInformation[kicker_team][i].chip) {
        isGettingDist = true;
        isWaiting = false;
        const OriginMessage &robot_vision = GlobalData::instance()->processRobot[0];
        chip_robot_pos = robot_vision.robot[kicker_team][i].pos;
    }
    if (isGettingDist) {
        double dist = recordChipData(i, power, send_power);
        if (dist > 0) { reset(); } // reset会导致输出数据减少
    }
}

void CAutoShootFit::getKickerMes(int t, int n, bool m) {
    kicker_team = t;
    i = n;
    mode = m;
    isWaiting = false;
}

void CAutoShootFit::getKickPower(int p, double sp) {
    power = p;
    send_power = sp;
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3000),QString("FlatPARAMTEST is running  1111111").toLatin1(),COLOR_GREEN);
}

double CAutoShootFit::recordFlatData(int id, int now_power, double send_power) {
    std::ofstream ratio_file("data/level_of_kick/data_online.txt", std::ios::app);
    double my_vel = GlobalData::instance()->maintain[0].ball->velocity.mod();
    if (my_maxvel < my_vel) {
        my_maxvel = my_vel;
    }
    if (my_oldid != id) {
        my_oldid = id;
        my_maxvel = -1.0;
    }
    if(ratio_file.is_open()) {
        bool isNew;
        ZSS::ZParamManager::instance()->loadParam(isNew,QString::fromStdString(fmt::format("RobotVersion/{:02d}_New?",id)));
        // file:write(string.format("%d",(power())())," ",average_ballvel," ",real_kicker, " " , 1, "\n")
        ratio_file << send_power <<" "<< my_vel << " " << id << " " << (isNew ? 1 : 0) << std::endl;
        ratio_file.close();
    }
    // qDebug() << "Flat " << id << " " << my_vel << " " << my_maxvel  << " " << send_power;
    return my_vel;
}

double CAutoShootFit::recordChipData(int id, int now_power, double send_power) {
    double dist = -1.0;
    CGeoPoint ball_pos = GlobalData::instance()->maintain[0].ball[0].pos;
    CGeoPoint car_pos = GlobalData::instance()->maintain[0].robot[kicker_team][id].pos;
    if(GlobalData::instance()->maintain[0].ball->ball_state_machine == 10 && -6000 < GlobalData::instance()->maintain[0].ball->best_predict_pos.x()
                && GlobalData::instance()->maintain[0].ball->best_predict_pos.x() < 6000){
        dist = (GlobalData::instance()->maintain[0].ball->best_predict_pos - chip_robot_pos).mod();
        std::ofstream ratio_file("data/level_of_kick/data_chip.txt", std::ios::app);
        if(ratio_file.is_open()) {
            bool isNew;
            ZSS::ZParamManager::instance()->loadParam(isNew,QString::fromStdString(fmt::format("RobotVersion/{:02d}_New?",id)));
            // file:write(string.format("%d",(power())())," ",average_ballvel," ",real_kicker, " " , 1, "\n")
            ratio_file << send_power <<" "<< dist << " " << id << " " << (isNew ? 1 : 0) << std::endl;
            ratio_file.close();
        }
    }
    return dist;
    // double my_dist = dist;
    // double ball_vel = GlobalData::instance()->maintain[0].ball[0].velocity.mod();
    // std::ofstream ratio_file("data/ChipData_one.txt", std::ios::app);
    // if(ratio_file.is_open()) {
    //     ratio_file << " " << id << " " << ball_vel << " " << my_dist << " " << now_power << " " << send_power << " " << ball_pos.x() << " " << ball_pos.y() << " " << car_pos.x() << " " << car_pos.y() << std::endl;
    //     ratio_file.close();
    // }
    // qDebug() << "Chip " << id << " " << ball_vel << " " << my_dist << " " << now_power << " " << send_power << " " << ball_pos.x() << " " << ball_pos.y() << " " << car_pos.x() << " " << car_pos.y();
    // return my_dist;
}

void CAutoShootFit::BayesShootFit(int id,double vel,int power, bool if_flat){//1 flat, 0 chip
    double a0, b0, c0;
    double min_power, max_power;
    QString key = "";
    QSettings *read_ini = new QSettings("kickparam_test.ini", QSettings::IniFormat);
    key = QString("Robot%1/%2_A").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    a0 = read_ini->value(key).toDouble();
    key = QString("Robot%1/%2_B").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    b0 = read_ini->value(key).toDouble();
    key = QString("Robot%1/%2_C").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    c0 = read_ini->value(key).toDouble();
    key = QString("Robot%1/%2_MIN").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    min_power = read_ini->value(key).toDouble();
    key = QString("Robot%1/%2_MAX").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    max_power = read_ini->value(key).toDouble();
    std::ofstream ratio_file("data/bayes.txt", std::ios::app);
    GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3200),QString("a,b,c:%1,%2,%3").arg(a0).arg(b0).arg(c0).toLatin1(),COLOR_RED);
    ratio_file << "a0 " << a0 << "b0 " << b0 << "c0 " <<c0<<std::endl;
    //used for test, because fendang is not in simulation
//    vel = 6000;
//    power = a0*1.1*vel*vel+b0*1.1*vel+c0*1.1;
    //
    ratio_file << "vel " << vel << "power " << power <<std::endl;
    double a_new, b_new, c_new;
    //x: 0-7000,y:0-127
    Eigen::Matrix<double, 3, 1> h;//h = (a,b,c)
    Eigen::Matrix<double, 3, 3> H;
    Eigen::Matrix<double, 3, 1> b;
    // Eigen::Matrix<double, 3, 3> H_test;
    //e:xi's invariance, a,b,c:their parameters
    //目前的方差设置方法，虽然直觉上是比较由可解释性的，但是在实际操作中，会让不同车的调节显著不同，所以换为关系式的。
    //我个人认为c的变化比前边两个剧烈，所以给的方差大一些
    double sigma_a2 = pow(a0*0.5,2);
    double sigma_b2 = pow(b0*0.5,2);
    double sigma_c2 = pow(c0*2,2);
    double sigma_e2 = pow(vel/30,2);
    double xi = vel;
    double yi = power; 
    // H<<pow(xi,4)/sigma_e2+1/sigma_a2  <<  pow(xi,3)/sigma_e2  <<  pow(xi,2)/sigma_e2
    //  <<pow(xi,3)/sigma_e2  <<  pow(xi,2)/sigma_e2+1/sigma_b2  <<  xi/sigma_e2
    //  <<pow(xi,2)/sigma_e2  <<  xi/sigma_e2                    <<  (1/sigma_e2+1/sigma_c2);
    H<<pow(xi,4)/sigma_e2+1/sigma_a2  ,  pow(xi,3)/sigma_e2  ,  pow(xi,2)/sigma_e2
     ,pow(xi,3)/sigma_e2  ,  pow(xi,2)/sigma_e2+1/sigma_b2   ,  xi/sigma_e2
     ,pow(xi,2)/sigma_e2  ,  xi/sigma_e2                     ,  (1/sigma_e2+1/sigma_c2);
    b<<-2*(pow(xi,2)*yi/sigma_e2+a0/sigma_a2)
     ,-2*(xi*yi/sigma_e2 + b0/sigma_b2)
     ,-2*(yi/sigma_e2+c0/sigma_c2);
    h = -0.5*H.inverse()*b;
    a_new = h(0,0);
    b_new = h(1,0);
    c_new = h(2,0);
    // H_test<<1  , 0  ,  0
    //  ,0  , 1   ,  0
    //  ,0  ,  0      , 0;
    Eigen::LLT<Eigen::MatrixXd> lltOfA(H); // compute the Cholesky decomposition of A 
    if(lltOfA.info() == Eigen::NumericalIssue) 
    { 
        ratio_file << "Possibly non semi-positive definitie matrix!"<<std::endl;
        ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl; 
    }
    else if( abs(a_new-a0)>abs(0.3*a0) or abs(b_new-b0)>abs(0.3*b0) or abs(c_new-c0)>abs(0.3*c0)) {
        ratio_file << "too large change!"<<std::endl;
        ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl; 
    }  
    else{
        if(online_fit)
        {
            ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl;
            key = QString("Robot%1/%2_A").arg(id).arg(if_flat ? "FLAT" : "CHIP");
            read_ini->setValue(key, a_new);
            key = QString("Robot%1/%2_B").arg(id).arg(if_flat ? "FLAT" : "CHIP");
            read_ini->setValue(key, b_new);
            key = QString("Robot%1/%2_C").arg(id).arg(if_flat ? "FLAT" : "CHIP");
            read_ini->setValue(key, c_new);
        }
        }
}
// void CAutoShootFit::BayesShootFit(int id,double vel[3],int power[3], bool if_flat){//1 flat, 0 chip
//     double a0, b0, c0;
//     double min_power, max_power;
//     QString key = "";
//     QSettings *read_ini = new QSettings("kickparam_test.ini", QSettings::IniFormat);
//     key = QString("Robot%1/%2_A").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     a0 = read_ini->value(key).toDouble();
//     key = QString("Robot%1/%2_B").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     b0 = read_ini->value(key).toDouble();
//     key = QString("Robot%1/%2_C").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     c0 = read_ini->value(key).toDouble();
//     key = QString("Robot%1/%2_MIN").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     min_power = read_ini->value(key).toDouble();
//     key = QString("Robot%1/%2_MAX").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     max_power = read_ini->value(key).toDouble();
//     std::ofstream ratio_file("data/bayes.txt", std::ios::app);
//     GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3200),QString("a,b,c:%1,%2,%3").arg(a0).arg(b0).arg(c0).toLatin1(),COLOR_RED);
//     ratio_file << "a0 " << a0 << "b0 " << b0 << "c0 " <<c0<<std::endl;
//     //used for test, because fendang is not in simulation
//     vel_batch[0] = 6000;
//     vel_batch[1] = vel_batch[0];
//     vel_batch[2] = vel_batch[0];
//     power_batch[0] = a0*1*vel[0]*vel[0]+b0*1*vel[0]+c0*1;
//     power_batch[1] = power_batch[0];
//     power_batch[2] = power_batch[0];
//     //
//     ratio_file << "vel " << vel << "power " << power <<std::endl;
//     double a_new, b_new, c_new;
//     //x: 0-7000,y:0-127
//     Eigen::Matrix<double, 3, 1> h;//h = (a,b,c)
//     Eigen::Matrix<double, 3, 3> H;
//     Eigen::Matrix<double, 3, 1> b;
//     // Eigen::Matrix<double, 3, 3> H_test;
//     double xi_sigma = vel[0]+vel[1]+vel[2];
//     double xi_pow2_sigma = pow(vel[0],2)+pow(vel[1],2)+pow(vel[2],2);
//     double xi_pow3_sigma = pow(vel[0],3)+pow(vel[1],3)+pow(vel[2],3);
//     double xi_pow4_sigma = pow(vel[0],4)+pow(vel[1],4)+pow(vel[2],4);
//     double yi_sigma = power[0]+power[1]+power[2]; 
//     //e:xi's invariance, a,b,c:their parameters
//     //目前的方差设置方法，虽然直觉上是比较由可解释性的，但是在实际操作中，会让不同车的调节显著不同，所以换为关系式的。
//     //我个人认为c的变化比前边两个剧烈，所以给的方差大一些
//     double sigma_a2 = pow(a0*0.5,2);
//     double sigma_b2 = pow(b0*0.5,2);
//     double sigma_c2 = pow(c0*2,2);
//     double sigma_e2 = pow(xi_sigma/90,2);
//     // H<<pow(xi,4)/sigma_e2+1/sigma_a2  <<  pow(xi,3)/sigma_e2  <<  pow(xi,2)/sigma_e2
//     //  <<pow(xi,3)/sigma_e2  <<  pow(xi,2)/sigma_e2+1/sigma_b2  <<  xi/sigma_e2
//     //  <<pow(xi,2)/sigma_e2  <<  xi/sigma_e2                    <<  (1/sigma_e2+1/sigma_c2);
//     H<<xi_pow4_sigma/sigma_e2+1/sigma_a2  ,  xi_pow3_sigma/sigma_e2  ,  xi_pow2_sigma/sigma_e2
//      ,xi_pow3_sigma/sigma_e2  ,  xi_pow2_sigma/sigma_e2+1/sigma_b2   ,  xi_sigma/sigma_e2
//      ,xi_pow2_sigma/sigma_e2  ,  xi_sigma/sigma_e2                     ,  (3/sigma_e2+1/sigma_c2);
//     b<<-2*(xi_pow2_sigma*yi_sigma/sigma_e2+a0/sigma_a2)
//      ,-2*(xi_sigma*yi_sigma/sigma_e2 + b0/sigma_b2)
//      ,-2*(yi_sigma/sigma_e2+c0/sigma_c2);
//     h = -0.5*H.inverse()*b;
//     a_new = h(0,0);
//     b_new = h(1,0);
//     c_new = h(2,0);
//     // H_test<<1  , 0  ,  0
//     //  ,0  , 1   ,  0
//     //  ,0  ,  0      , 0;
//     Eigen::LLT<Eigen::MatrixXd> lltOfA(H); // compute the Cholesky decomposition of A 
//     if(lltOfA.info() == Eigen::NumericalIssue) 
//     { 
//         ratio_file << "Possibly non semi-positive definitie matrix!"<<std::endl;
//         ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl; 
//     }
//     else if( abs(a_new-a0)>abs(0.1*a0) or abs(b_new-b0)>abs(0.1*b0) or abs(c_new-c0)>abs(0.1*c0)) {
//         ratio_file << "too large change!"<<std::endl;
//         ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl; 
//     }  
//     else{
//         if(online_fit)
//         {
//             ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl;
//             key = QString("Robot%1/%2_A").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//             read_ini->setValue(key, a_new);
//             key = QString("Robot%1/%2_B").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//             read_ini->setValue(key, b_new);
//             key = QString("Robot%1/%2_C").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//             read_ini->setValue(key, c_new);
//         }
//         }
// }
