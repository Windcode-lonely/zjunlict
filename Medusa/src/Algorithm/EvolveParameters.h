#ifndef PASSUPGRADING_H
#define PASSUPGRADING_H
#include <QUdpSocket>
//#include "string.h"
#include "VisionModule.h"
#include "singleton.hpp"
class CDataModule
{
public:
    CDataModule();
    void collectData(const CVisionModule* pVision);
    void send();
    void run();
    void receive();
    void showfreekickstatus();
    float* GetUpdatedData(){return UpdatedParameters;}
private:
    QUdpSocket sender;
    QUdpSocket receiver;
    QByteArray _data;

    bool ball_out;
    bool Shooted;
    bool Goaliehasit;
    bool passed;
    bool testmode;
    bool showstatus;
    bool leaderchanged;
    int passer;
    int leader;
    QString msg_qstring;
    float* PassTimeParameters;
    float* UpdatedParameters;
};
typedef Singleton<CDataModule> DataModule;
#endif // PASSUPGRADING_H
