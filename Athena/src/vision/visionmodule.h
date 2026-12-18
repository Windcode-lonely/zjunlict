#ifndef __VISIONMODULE_H__
#define __VISIONMODULE_H__

#include <QObject>
#include <QUdpSocket>
#include <QMutex>
#include "singleton.hpp"
#include "vision_detection.pb.h"
#include "staticparams.h"
#include "messageformat.h"
class CVisionModule : public QObject {
    Q_OBJECT
  public:
    CVisionModule(QObject *parent = 0);
    void udpSocketConnect(bool);
    void udpSocketDisconnect();
    void parse(void *, int);
    void setIfEdgeTest(bool);
    bool showIfEdgeTest();
    quint16 getFPS();
    bool dealWithData();
    void setInterfaceIndex(const int);
  signals:
    void needDraw();
  public slots:
    void storeData();
  private:
    CGeoPoint saoConvert(CGeoPoint);
    double saoConvert(double);
    void edgeTest();
    void udpSend();
    void checkCommand();
    void saveData();
    QUdpSocket udpReceiveSocket, udpSendSocket;
    QHostAddress groupAddress;
    quint64 counter;
    int interface;
    int vision_port;
    int saoAction;
    bool collectNewVision();
    bool IF_EDGE_TEST;
    bool isupdating;
    Vision_DetectionFrame detectionFrame;
    QString cameraSet[4];
    QMutex udpSendMutex;
};
typedef Singleton <CVisionModule> VisionModule;
#endif // __VISIONMODULE_H__
