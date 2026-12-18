#ifndef DUBINSCURVE_H
#define DUBINSCURVE_H
#include <skill/PlayerTask.h>

class DubinsCurve
{
public:
    DubinsCurve(const CGeoPoint startPos, const double start_dir, const CGeoPoint finalPos, const double final_dir, const double radius, const CVisionModule* pVision, const double obs_radius, CGeoPoint& pcenter1, CGeoPoint& p1, int& isAntiCircle1, CGeoPoint& pcenter2, CGeoPoint& p2, int& isAntiCircle2);
    void LSL(const double alpha, const double beta, const double d, double& t, double& p, double& q);
    void RSR(const double alpha, const double beta, const double d, double& t, double& p, double& q);
    void LSR(const double alpha, const double beta, const double d, double& t, double& p, double& q);
    void RLR(const double alpha, const double beta, const double d, double& t, double& p, double& q);
    void RSL(const double alpha, const double beta, const double d, double& t, double& p, double& q);
    void LRL(const double alpha, const double beta, const double d, double& t, double& p, double& q);
    void choosePath(const double alpha, const double beta, const double d, double& t, double& p, double& q, QString path);
    void messageCal(CGeoPoint& pcenter1, CGeoPoint& p1, int& isAntiCircle1, CGeoPoint& pcenter2, CGeoPoint& p2, int& isAntiCircle2, double t, double p, double q, QString path_mode);
    void plotPath(CGeoPoint& pcenter1, CGeoPoint& p1, int& isAntiCircle1, CGeoPoint& pcenter2, CGeoPoint& p2, int& isAntiCircle2);
    double dist_point2cir(const CGeoPoint center, const CGeoPoint pin, const CGeoPoint pout, const int isAntiCircle, const CGeoPoint p);
private:
    CGeoPoint _startPos;
    double _start_dir;
    CGeoPoint _finalPos;
    double _final_dir;
    double _radius;
    CGeoPoint _obsPos;
    double _obs_radius;
};

#endif // DUBINSCURVE_H

