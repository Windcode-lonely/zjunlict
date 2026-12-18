#ifndef __QUADROTOR_TRAJ_H__
#define __QUADROTOR_TRAJ_H__
#include <Eigen/Eigen>
#include <vector>
namespace quad{
typedef Eigen::Matrix<double, 9, 1> Vector9d;
double estimateTime(Eigen::VectorXd x1, Eigen::VectorXd x2);
std::vector<Vector9d> computeTraj(const Eigen::VectorXd state1, const Eigen::VectorXd state2, const double time_to_goal, const double dt);
std::vector<double> cubic(double a, double b, double c, double d);
std::vector<double> quartic(double a, double b, double c, double d, double e);
}
#endif // __QUADROTOR_TRAJ_H__
