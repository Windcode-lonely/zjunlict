#ifndef ROBOTSENSOR_H
#define ROBOTSENSOR_H
#include "staticparams.h"
#include "singleton.hpp"
#include <ctime>
struct RobotInformation {
    bool infrared;
    bool flat;
    bool chip;
    double battery;
    double capacitance;
    bool needreport;
    double imuDir;
    double rawImuDir;
    double imuRotateDir;
    bool imucleaned;
    bool imuavailable;
    bool wifiMulticast;
    bool haveIMU;
    time_t lastReceiveTime;
    std::string ip;
    RobotInformation(): infrared(false), flat(false), chip(false), battery(0), capacitance(0), needreport(false), imuDir(0), rawImuDir(0), imuRotateDir(0), imucleaned(false), imuavailable(false),haveIMU(false),wifiMulticast(false){}

//    RobotInformation(): infrared(false), flat(false), chip(false), battery(0), capacitance(0) {}
};

class CRobotSensor
{
public:
    CRobotSensor();
    // imu
    void imureset(int team);
    void imuClean(int team);
    void imuClean(int team, int id);
    void imucheck(int team);
    double imuZero[PARAM::TEAMS][PARAM::ROBOTNUM];// for IMU
    int imuCorrect[PARAM::TEAMS][PARAM::ROBOTNUM];
    int cleancount;
    void testforIMU();
    bool imuend;
    bool imucleaning[PARAM::TEAMS];
    bool MedusaOn;

};
typedef Singleton<CRobotSensor> RobotSensor;
#endif // ROBOTSENSOR_H

