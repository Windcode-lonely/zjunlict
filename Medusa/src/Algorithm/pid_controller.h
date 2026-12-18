#ifndef __PID_CONTROLLER_H__
#define __PID_CONTROLLER_H__
#include "geometry.h"
#include <QString>
#include <QObject>
#include <QCoreApplication>
#include <QDebug>
#include <QDateTime>
#include <fstream>
class pid_controller{
public:
	pid_controller();
	pid_controller(double p, double i, double d, double _min, double _max, bool file_output=false, QString output_path="");
    ~pid_controller();
	double control(double error, double target=-99999);
	void reset();
	void set_param(double p, double i, double d, double, double);
	// void show_after(const CGeoPoint& pos);
	// void show_before(const CGeoPoint& pos);
	void open_file();
	void enable_file_output(bool enable, QString output_path);
private:
	double _p;
	double _i;
	double _d;
	double _max;
	double _min;
	double _pre_error;
	double _integral;
	double _output;

	// fille output
	long start_time;
	bool _file_output;
	QString _output_path;
	std::ofstream output_file;

};
#endif // __PID_CONTROLLER_H__