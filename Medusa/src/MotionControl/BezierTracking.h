#ifndef BEZIERTRACKING_H
#define BEZIERTRACKING_H
#include "geometry.h"
#include "WorldDefine.h"
#include "VisionModule.h"
#include <Eigen/Core>
#include <vector>

class BezierTracking
{
public:
    BezierTracking();
    BezierTracking(CGeoPoint startPos, CGeoPoint endPos, CVector V0, CVector Vt, PlayerCapabilityT capability, double);
//    BezierTracking(CGeoPoint startPos, CGeoPoint endPos, CVector V0, CVector Vt, PlayerCapabilityT capability);
    BezierTracking(CGeoPoint startPos, CGeoPoint endPos, CGeoPoint P1, CGeoPoint P2, CVector V0, CVector Vt, PlayerCapabilityT capability, double);
    double expectedTime();
    CVector getTrackingVelocity(CGeoPoint, CVector, double);
    CVector getTrackingVelocityTra(PlayerPoseT, double, double&);
    CVector getTrackingVelocity(CGeoPoint, CVector, PlayerCapabilityT capability, double, double&);
    double trackingError(CGeoPoint, CVector);
    CGeoPoint getTrackingPoint(CGeoPoint, CVector, double& u, double& index);
    CGeoPoint getTrackingPoint(double, double&);
    double polinomialX(double x);
    double polinomialY(double y);
    void generateUt(CVector, CVector, double); // double s
    void generateUtTra(CVector, CVector); // tixing
    CVector Curvature(double u);
    void MpcTracking(double distance, double& velocity_Y, double dirDiff, double& rotVel, int index, double velocityNow);
    void ShengJin(double a,double b,double c,double d, std::vector<double> &X123);
    void generatePayback();
    double solute_T(double a, double b, double c, double initial);
    double checkRotAcc(int start, int index);
    double checkRotAcc(int start, int index, double dudt);
    void checkPath();
    bool CheckCollision(const CVisionModule*, int);

private:
    // path
    double _A0, _A1, _A2, _A3, _B0, _B1, _B2, _B3;
    // trajectory u(t) = A*t^3 + B*t^2 + C*t
    double A, B, C;
    double _expectedtime;
    int last_index;
    double _length;
    CGeoPoint _startPos, _targetPos, _P1, _P2;
    Eigen::Matrix2d _Payback;
    std::vector<CGeoPoint> posList;
    double _pointNum;
    std::vector<double> distanceList;
    double _startTime;
    double _V0, _Vt;
    double _maxspeed, _maxAcc, _maxDec, _maxRot, _maxRotAcc;
    double _phi_1, _phi_2;
    double _t1, _t2, _t3;
    double _distance1, _distance2;

};

#endif // BEZIERTRACKING_H
