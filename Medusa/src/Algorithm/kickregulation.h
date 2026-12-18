#ifndef KICKREGULATION_H
#define KICKREGULATION_H

#include "singleton.hpp"
#include "geometry.h"
#include "staticparams.h"
#include <deque>

template <typename T>
class SlideWindow {
    private:
        std::deque<T> data;
        size_t maxSize;
    public:
        SlideWindow(size_t size) : maxSize(size) {}

        void add(const T& value) {
            if (data.size() == maxSize) {
                data.pop_front();
            }
            data.push_back(value);
        }

        double average() const {
            double sum = 0;
            for (const auto& value : data) {
                sum += value;
            }
            return sum / data.size();
        }

        void clear() {
            data.clear();
        }
};

class CKickRegulation
{
public:
    CKickRegulation();
    bool regulate(int player, const CGeoPoint& target, double& needBallVel, double& playerDir, bool isChip = false);
    double regulateCheck(int player, double needBallVel, double needDir, bool isChip = false, double tolerance = 0.08, bool isTurnAroundBall = false, bool forceDebug = false);
    double predict(const int player,const double needBallVelMod,const bool isChip,double& predictDir);
    double getRegulateTouchPower(double needpower, double alpha, double beta, double inVel, double e, bool isChip);
    CVector predictWithKickPower(const int player,const double kickPower, const bool isChip=false, bool forceDebug=false);
    CVector getRegulateFlatVel(const int player, double needBallVel, double needDir);
    double getRegulateAngle(const int player);
    double getZbreakRegulateAngle(const int player);
    double getBallVel(int player, double& needBallVel, double needDir, bool forceDebug=false);
private:
    CVector getRobotSupportVel(int player, bool forceDebug = false);
    bool needCompensateAngle;
    int rotateDirection;
    int getBallRotateDirection[PARAM::Field::MAX_PLAYER] = {};
    SlideWindow<double> needDirHistory;
    SlideWindow<double> needBallVelHistory;
    SlideWindow<double> rotateVelHistory;
};
typedef Singleton<CKickRegulation> KickRegulation;
#endif // KICKREGULATION_H
