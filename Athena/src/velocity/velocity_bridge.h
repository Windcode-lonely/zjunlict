// =============================================================================
// velocity_bridge.h — 本体速度融合的 Athena 侧桥接层
//
// 设计约束（重要）：
//   1. 本文件**不包含任何 Qt 头文件**，只用 C++17 标准库。这样才能：
//      a) 单独用 g++ 编译做离线自测（见 sim/vp_selftest.cpp）；
//      b) 将来整体搬到固件/CM4 侧时不用重写。
//   2. header-only，不需要改 .pro 的 SOURCES，也没有 moc 需求。
//   3. 默认关闭（cfg::kEnabled = false）。开着但没有 IMU 数据时，get() 返回
//      valid=false，调用方自动回退到原有逻辑 —— 不会因为集成而变差。
//
// 数据流：
//   actionmodule.cpp  (通信线程, ~75Hz)  ──pushImu()──┐
//                                                      ├─► BayesEstimator(每车一个)
//   dealrobot.cpp     (视觉线程, 70Hz)   ──pushVision()┘         │
//                                                                ▼
//                                              get() ─► robot.raw_vel  (cm/s, 世界系)
//
// 单位约定：桥接层内部一律 m / m·s⁻¹ / rad；对 Athena 暴露 cm / cm·s⁻¹。
//           （Athena 全程用 cm，混用单位是这类模块最常见的 bug 来源）
// =============================================================================
#ifndef ATHENA_VELOCITY_BRIDGE_H
#define ATHENA_VELOCITY_BRIDGE_H

// ---------------------------------------------------------------------------
// 滤波引擎选择
//   默认：UKF + 变分贝叶斯自适应噪声（vp_bayes.h）
//   定义 VP_USE_EKF 可退回原 EKF（vp_ekf.h），用于 A/B 对照或紧急回滚。
//   两者接口对齐，桥接层其余代码完全不用改。
// ---------------------------------------------------------------------------
#ifdef VP_USE_EKF
#include "vp_ekf.h"
using Engine = BayesEstimator;
#else
#include "vp_bayes.h"
using Engine = vp::UkfEstimator;
#endif

#include <cmath>
#include <cstring>
#include <mutex>

namespace vpbridge {

// ---------------------------------------------------------------------------
// 编译期默认配置（运行时可用 setEnabled / setVisionDelay 覆盖）
// ---------------------------------------------------------------------------
namespace cfg {
    constexpr bool   kEnabled          = false; // 总开关：先关着，验证完再开
    constexpr bool   kImuAxisConfirmed = false; // imu_data 轴序的物理自检是否已通过
    // 视觉端到端延迟 = 通信延迟 + 视觉 4 维 KF 的群延迟。
    // dealrobot.cpp 里 TOTAL_LATED_FRAME = 2.5 帧 @70Hz ≈ 0.036s；
    // 4 维 KF（R/Q=500）另贡献约 3~4 帧 ≈ 0.03~0.05s。
    // 改 TOTAL_LATED_FRAME 时必须同步改这里。实测标定方法见文档 §5。
    constexpr double kVisionDelaySec   = 0.070;
    // 在线延迟估计：开启后 kVisionDelaySec 仅作为初值/回退。
    //
    // 2026-12-04 修订：默认改为 **关闭**。
    //   在平顺运动（随机路点/正弦）下它确实好用，但在"急停-急转-再冲刺"工况下
    //   会退化：影子轨迹是纯 IMU 积分，漂移随时间增长，导致"越早的候选时刻参考
    //   越准"，后验被系统性推向大延迟（实测 估出 ≈ 0.8×真值 + 40 ms）。
    //   后果是急刹段 RMS 从 3.3 涨到 8.3 cm/s（见 本体速度感知_急转工况.md §5.2）。
    //   足球比赛急停急转很频繁，所以默认改为"实测一次写死"更稳。
    // 想用时：setAutoVisionDelay(true)，并观察 get().delayMs 是否稳定在 60~100 ms。
    constexpr bool   kAutoVisionDelay  = false;
    constexpr double kVisionVelSigma   = 0.04;  // m/s，视觉速度噪声
    constexpr double kVisionYawSigma   = 0.02;  // rad，视觉 yaw 噪声（≈1.15°）
    constexpr double kGyroZSign        = 1.0;   // 陀螺 z 轴符号：装配朝下时填 -1
    constexpr double kCalibTimeSec     = 1.5;   // 开机静置标定
    constexpr int    kMaxTeams         = 2;
    constexpr int    kMaxRobots        = 16;
}

// 对外输出
struct Out {
    double vx = 0.0;         // cm/s，世界系
    double vy = 0.0;         // cm/s，世界系
    double yaw = 0.0;        // rad
    bool   valid = false;    // 是否可用于替换 raw_vel
    bool   calibrated = false;
    double covVx = 0.0;      // m²/s²，方便上层做置信度显示
    long   visionUsed = 0;
    long   visionRejects = 0;
    double delayMs = 0.0;    // 在线延迟估计值（ms）；未启用时为 0
    double wheelScale = 1.0; // 在线轮速尺度（v_true = s · v_轮速）；无轮速输入时恒为 1
};

// ---------------------------------------------------------------------------
// imu_data[12] 的解析（轴序来源见 robot-cm4/component/robot.cpp:420-459）
//   [0..2] 加速度 m/s²   [3] 温度   [4..6] 角速度 deg/s
//   [7] 电压   [8..10] 姿态角 deg   [11] 版本号（非0=有效）
// ---------------------------------------------------------------------------
struct ImuFrame {
    double ax, ay, az;      // m/s²（比力，含重力）
    double gx, gy, gz;      // rad/s
    bool   ok;
};

inline ImuFrame parseImu12(const float* d, int n, bool axis_confirmed) {
    ImuFrame f{0, 0, 0, 0, 0, 0, false};
    if (!axis_confirmed || d == nullptr || n < 12) return f;
    if (d[11] == 0.0f) return f;                        // 版本号为 0 => 无效帧
    const double DEG2RAD = 0.017453292519943295;
    f.ax = d[0]; f.ay = d[1]; f.az = d[2];
    f.gx = d[4] * DEG2RAD; f.gy = d[5] * DEG2RAD; f.gz = d[6] * DEG2RAD;
    f.ok = true;
    return f;
}

// EKF 版（VP_USE_EKF）没有在线延迟估计，这里退化为空操作
inline void _setAutoDelay(Engine& e, bool on) {
#ifdef VP_USE_EKF
    (void)e; (void)on;
#else
    e.setVisionAutoDelay(on);
#endif
}
// EKF 版没有在线轮速尺度估计，返回 1.0（不缩放）
inline double _wheelScale(const Engine& e) {
#ifdef VP_USE_EKF
    (void)e; return 1.0;
#else
    return e.wheelScale();
#endif
}
inline double _estDelayMs(const Engine& e, bool on) {
#ifdef VP_USE_EKF
    (void)e; (void)on; return 0.0;
#else
    return on ? e.estimatedDelay() * 1000.0 : 0.0;
#endif
}

// ---------------------------------------------------------------------------
// 全局桥（每车一个 EKF，单锁保护）
// ---------------------------------------------------------------------------
class VelocityBridge {
public:
    static VelocityBridge& instance() {
        static VelocityBridge inst;
        return inst;
    }

    void setEnabled(bool on) { enabled_ = on; }
    bool enabled() const { return enabled_; }
    /** 显式指定延迟（会关闭在线估计，回到固定值模式） */
    void setVisionDelay(double s) {
        vision_delay_ = (s > 0.0 ? s : 0.0);
        auto_delay_ = false;
    }
    double visionDelay() const { return vision_delay_; }
    void setAutoVisionDelay(bool on) { auto_delay_ = on; }
    bool autoVisionDelay() const { return auto_delay_; }
    /** imu_data 轴序是否已通过物理自检（四条：静置/抬头/左转/断线）*/
    void setImuAxisConfirmed(bool on) { axis_confirmed_ = on; }
    bool imuAxisConfirmed() const { return axis_confirmed_; }
    void setGyroZSign(double s) { gyro_z_sign_ = (s < 0.0 ? -1.0 : 1.0); }

    /** 只清某一台车的滤波器（例如该车重新上电） */
    void resetRobot(int team, int id) {
        if (!_idxOk(team, id)) return;
        std::lock_guard<std::mutex> lk(mtx_);
        Slot& s = slot_[team][id];
        s.est.reset();
        s.est.setCalibTime(cfg::kCalibTimeSec);
        s.est.enableVision(true);
        s.est.setVisionNoise(cfg::kVisionVelSigma);
        s.est.setVisionYawNoise(cfg::kVisionYawSigma);
        s.est.setVisionMaxDelay(0.5);
        s.t_imu = 0.0;
        s.have_imu = false;
        s.last_imu_wall = 0.0;
    }

    /**
     * 通信线程：每收到一帧 Robot_Status 调用一次。
     * @param imu12   pb_status.imu_data() 的 12 个 float
     * @param t_wall  该帧的到达时刻（秒，与 pushVision 用同一个时钟）
     */
    void pushImu(int team, int id, const float* imu12, int n, double t_wall) {
        if (!enabled_ || !_idxOk(team, id)) return;

        ImuFrame f = parseImu12(imu12, n, axis_confirmed_);
        if (!f.ok) return;

        std::lock_guard<std::mutex> lk(mtx_);
        Slot& s = slot_[team][id];

        if (!s.have_imu) {                      // 首帧：只记时刻
            s.have_imu = true;
            s.t_imu = 0.0;
            s.last_imu_wall = t_wall;
            return;
        }

        double dt = t_wall - s.last_imu_wall;
        // 时间戳异常（乱序/长间隔）时回退到名义周期，避免一次坏时间戳炸掉积分
        if (!(dt > 0.0) || dt > 0.25) dt = 1.0 / 75.0;
        s.last_imu_wall = t_wall;

        f.gz *= gyro_z_sign_;                   // 若 IMU 装反，这里翻符号
        s.est.setWheelSpeed(0.0, false);        // 轮速解算层未接入（见文档 P1）
        s.est.predict(f.ax, f.ay, f.az, f.gx, f.gy, f.gz, dt);
        s.est.update_att(f.ax, f.ay, f.az);
    }

    /**
     * 视觉线程：每帧视觉调用一次（喂"未被指令覆盖"的视觉速度）。
     * @param vx_cms, vy_cms  视觉 4 维 KF 输出的世界系速度（cm/s）
     * @param yaw_rad         视觉 yaw（rad）
     * @param t_wall          当前视觉帧处理时刻（秒）
     */
    void pushVision(int team, int id, double vx_cms, double vy_cms,
                    double yaw_rad, double t_wall) {
        if (!enabled_ || !_idxOk(team, id)) return;
        std::lock_guard<std::mutex> lk(mtx_);
        Slot& s = slot_[team][id];
        if (!s.have_imu) return;

        _setAutoDelay(s.est, auto_delay_);
        s.est.update_vision_delayed(vx_cms * 0.01, vy_cms * 0.01, vision_delay_);
        s.est.update_yaw_delayed(yaw_rad, vision_delay_);
        s.last_vis_wall = t_wall;
    }

    Out get(int team, int id) const {
        Out o;
        if (!enabled_ || !_idxOk(team, id)) return o;
        std::lock_guard<std::mutex> lk(mtx_);
        const Slot& s = slot_[team][id];
        if (!s.have_imu) return o;
        o.vx = s.est.getVx() * 100.0;
        o.vy = s.est.getVy() * 100.0;
        o.yaw = s.est.getYaw();
        o.calibrated = s.est.isCalibrated();
        o.covVx = s.est.covVx();
        o.visionUsed = s.est.visionUsed();
        o.visionRejects = s.est.visionRejects();
        o.delayMs = _estDelayMs(s.est, auto_delay_);
        o.wheelScale = _wheelScale(s.est);
        // 标定未完成时不冒充可用值：调用方继续用旧逻辑
        o.valid = o.calibrated;
        return o;
    }

private:
    VelocityBridge() {
        enabled_ = cfg::kEnabled;
        vision_delay_ = cfg::kVisionDelaySec;
        auto_delay_   = cfg::kAutoVisionDelay;
        axis_confirmed_ = cfg::kImuAxisConfirmed;
        gyro_z_sign_    = cfg::kGyroZSign;
    }

    struct Slot {
        Engine est;
        bool   have_imu = false;
        double t_imu = 0.0;
        double last_imu_wall = 0.0;
        double last_vis_wall = 0.0;
    };

    static bool _idxOk(int team, int id) {
        return team >= 0 && team < cfg::kMaxTeams && id >= 0 && id < cfg::kMaxRobots;
    }

    bool   enabled_;
    bool   axis_confirmed_;
    double gyro_z_sign_;
    double vision_delay_;
    bool   auto_delay_;
    mutable std::mutex mtx_;
    Slot   slot_[cfg::kMaxTeams][cfg::kMaxRobots];
};

} // namespace vpbridge

#endif // ATHENA_VELOCITY_BRIDGE_H
