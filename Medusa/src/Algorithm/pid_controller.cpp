#include "pid_controller.h"
#include <filesystem>
#include <iostream>
pid_controller::pid_controller():pid_controller(0,0,0,0,0,false,""){
    start_time = QDateTime::currentMSecsSinceEpoch();
}

pid_controller::pid_controller(double p, double i, double d, double _min, double _max, bool file_output, QString output_path){
    set_param(p,i,d,_min,_max);
    _pre_error = 0;
    _integral = 0;
    _output = 0;
    _file_output = file_output;
    _output_path = output_path;
    
    if(_file_output) open_file();

    start_time = QDateTime::currentMSecsSinceEpoch();
}

pid_controller::~pid_controller(){
    if(output_file.is_open()) output_file.close();
}

void pid_controller::open_file(){
    if(!output_file.is_open()){
        output_file.open(_output_path.toStdString(), std::ios::out | std::ios::app);
        if(!output_file.is_open()){
            qDebug() << "Open file failed";
            qDebug() << "Current path: " << QCoreApplication::applicationDirPath();
        }
        else{
            qDebug() << "Open file success";
        }
    }

}

void pid_controller::enable_file_output(bool enable, QString output_path) {
    _file_output = enable;
    _output_path = QCoreApplication::applicationDirPath() + "/data/pid/" + output_path; 

    // clear file
    if(_file_output){
        output_file.open(_output_path.toStdString(), std::ios::out | std::ios::trunc);
        output_file.close();
    }

    // if(_file_output) open_file();

    // std::filesystem::path path = _output_path.toStdString();
    // if(!std::filesystem::exists(path.parent_path())){
    //     // std::filesystem::create_directories(path.parent_path());
    //     qDebug() << "path not exist";
    // }
    // else {
    //     qDebug() << "path exist";
    
    // }
    // have tested: path exist
}

double pid_controller::control(double error, double target){
    double pout = _p * error;
    double iout = _i * _integral;
    double dout = _d * (error - _pre_error);
    double output = pout + iout + dout;
    if(output > _max) output = _max;
    else if(output < _min) output = _min;
    _pre_error = error;
    _integral += error;
    _integral *= 0.9;
    if (_integral > _max) _integral = _max;
    else if (_integral < _min) _integral = _min;
    _output = output;

    if(_file_output && target != -99999){
        qDebug() << "output_path: " << _output_path;
        output_file.open(_output_path.toStdString(), std::ios::out | std::ios::app);
        qDebug() << "output_file.is_open(): " << output_file.is_open();
        output_file << QDateTime::currentMSecsSinceEpoch() - start_time << " " << target << " " << target - error << std::endl;
        qDebug() << QDateTime::currentMSecsSinceEpoch() - start_time << " " << target << " " << target - error;
        output_file.close();
    }

    return _output;
}

void pid_controller::set_param(double p, double i, double d, double _min, double _max){
    this->_p = p;
    this->_i = i;
    this->_d = d;
    this->_max = _max;
    this->_min = _min;
}

void pid_controller::reset(){
    _pre_error = 0;
    _integral = 0;
    _output = 0;
}

// void pid_controller::show_before(CGeoPoint pos)
// {
//     GDebugEngine::Instance()->gui_debug_msg(pos+ CVector(-1000, 1100), QString("I:%1, pre_e:%2").arg(_integral).arg(_pre_error).toLatin1());
// }

// void pid_controller::show_after(CGeoPoint pos)
// {
//     GDebugEngine::Instance()->gui_debug_msg(pos+ CVector(-1000, 1200), QString("e:%1, out:%2").arg(_pre_error).arg(_output).toLatin1());
// }
