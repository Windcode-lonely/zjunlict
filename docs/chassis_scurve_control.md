# 底层 S 曲线车控模式说明

本文档说明新增的 `Chassis S-Curve` 运动控制模式、相关代码位置、单位换算、参数同步方式和调参流程。

## 1. 背景

新的 STM32 车控层 `robot.cpp` 并不是直接把上层速度指令送入逆解。对平动 x/y 轴，底层会从当前规划速度到最新目标速度重新生成一段 jerk 限制的 S 曲线：

1. Medusa/CM4 下发 `robot_vel[x/y]` 速度目标。
2. `Robot::motion_planner()` 检测目标速度是否变化。
3. 每个轴建立一份 `AxisMotionPlan`。
4. 加速度按 jerk 增大，必要时保持恒定加速度，再按 jerk 回到 0。
5. 积分得到 `robot_real_vel[x/y]`，再进入 `ik_solve()`。

原先 Medusa 层使用 CMU/梯形规划生成一个逐帧变化的速度曲线；底层收到这个已经被平滑过的速度后又做一次 S 曲线平滑。两个规划串联会造成响应明显滞后，尤其是到点前减速会比上层预测更晚。

新增模式的思路是：保留原有规划方式，同时增加一个可开关的新路径。新路径在 Medusa 层只做“何时给高速目标、何时切到终端速度”的判断，实际速度爬升和减速交给底层 S 曲线车控完成。

## 2. 控制模式

### 2.1 原有模式

`CGotoPositionV2` 默认仍走旧逻辑：

```cpp
control.makeCmTrajectory(...);
usedtime = predictedTime(...);
```

该模式中，Medusa 使用 CMU/梯形模型计算下一帧速度，底层再基于收到的速度目标做自己的 S 曲线过渡。

### 2.2 新增 Chassis S-Curve 模式

启用条件在 `GotoPosition.cpp` 中：

```cpp
UseChassisSCurve && isNew && !isSim
```

也就是说，只有 `CGotoPositionV2/UseChassisSCurve=true`、车辆通信类型为新车、且当前不是仿真时才启用。仿真和旧车保持原有路径。

启用后调用：

```cpp
control.makeChassisSCurveTrajectory(...);
usedtime = predictedTimeChassisSCurve(...);
```

对车辆局部坐标系的 x/y 轴，新模式逐帧执行：

- 剩余距离大于预测刹车距离时，下发该方向最大速度目标。
- 剩余距离小于等于“刹车距离 + 延迟距离 + 额外缓冲”时，下发终端速度。
- 零速到点时，终端速度就是 `0`，此时底层开始按自己的 S 曲线减速。

因此它不是纯数学意义上的 bang-bang 加速度控制，而是“上层 bang-bang-like 速度目标 + 底层 jerk-limited S 曲线执行”。

## 3. 主要代码路径

### 3.1 `Medusa/src/Strategy/skill/GotoPosition.cpp`

新增参数加载：

```cpp
CGotoPositionV2/UseChassisSCurve
CGotoPositionV2/ChassisSCurvePlannerDt
CGotoPositionV2/ChassisSCurveLatency
CGotoPositionV2/ChassisSCurveStopBuffer
```

每帧执行时会重新从 `ZParamManager` 读取：

- `MNormalAcc_New`
- `MNormalDec_New`
- `JerkLimit`
- `ChassisSCurvePlannerDt`
- `ChassisSCurveLatency`
- `ChassisSCurveStopBuffer`

这样在面板或 `zss.ini` 中调参后，不需要重建 skill 对象即可影响软件预测和下发参数。

启用新模式时，旧的近点 `alpha` 缩速被跳过。原因是 `alpha` 会在上层重新制造一个速度缓变过程，使“何时切到终端速度”的判断和底层实际模型不一致。

### 3.2 `Medusa/src/MotionControl/ControlModel.cpp/.h`

新增接口：

```cpp
makeChassisSCurveTrajectory(...)
```

该接口只是一个薄封装：

- 清空 `_pathList`。
- 调用 `goto_point_omni_chassis_scurve()`。
- 将结果写入 `_nextStep`。

这样 `GotoPosition` 仍然通过 `CControlModel` 调用运动规划，下游 DSS 和命令发送接口不需要新增数据结构。

### 3.3 `Medusa/src/MotionControl/CMmotion.cpp/.h`

核心新增函数如下：

```cpp
ChassisSCurveAxisState
```

保存一个轴的软件预测状态，包括当前速度、当前加速度、目标速度、S 曲线时间段和是否正在执行规划。

```cpp
init_scurve_axis_plan()
```

按底层 `robot.cpp` 的模型建立速度过渡段。小速度变化使用三角形加速度曲线；大速度变化使用 jerk 上升、恒加速度、jerk 下降的曲线。

```cpp
step_scurve_axis()
```

模拟底层一个控制周期：

1. 目标速度变化或旧规划完成时重新规划。
2. 从 S 曲线中采样参考加速度和参考速度。
3. 当前加速度按 jerk 限制追踪参考加速度。
4. 按加速/减速方向限制加速度上限。
5. 积分得到预测速度。

```cpp
scurve_axis_command()
```

在线决策当前轴该下发哪个速度目标：

- 还没到刹车点：返回 `dir * max_speed`。
- 到达刹车点：返回 `final_velocity`。

刹车点判断包含：

```text
预测 S 曲线刹车距离 + 当前速度带来的命令延迟距离 + stop_buffer
```

```cpp
goto_point_omni_chassis_scurve()
```

将全局目标转换到车辆局部坐标系，分别计算局部 x/y 轴目标速度，再转回全局速度写入 `nextStep`。角度控制仍沿用原有角速度规划。

```cpp
predictedTimeChassisSCurve()
```

使用同一套切换逻辑预测到点时间，避免 strategy 层时间估计还使用旧梯形模型。

### 3.4 `Medusa/src/Simulator/CommandInterface.cpp`

新增：

```cpp
scaledParam()
setChassisLimitParams()
```

`sendCommands()` 每帧创建 `Robot_Command` 后调用 `setChassisLimitParams()`，把运行时参数写入 protobuf：

```text
CGotoPositionV2/MNormalAcc_New    -> xy_max_acc_x/y
CGotoPositionV2/MNormalDec_New    -> xy_max_dec_x/y
CGotoPositionV2/JerkLimit         -> xy_max_jerk_x/y
CGotoPositionV2/RotationSpeed_New -> yaw_max_vel * 1000
CGotoPositionV2/RotationAcc_New   -> yaw_max_acc * 1000
CGotoPositionV2/AngJerkLimit      -> yaw_max_jerk * 1000
```

这一步只保证软件层把参数写进命令 protobuf。硬件侧是否生效，还取决于 CM4/STM32 解码链路是否读取这些字段。

### 3.5 `Medusa/share/proto/zss_cmd.proto`

`Robot_Command` 增加字段：

```proto
sint32 xy_max_acc_x = 22;
sint32 xy_max_acc_y = 23;
sint32 xy_max_jerk_x = 24;
sint32 xy_max_jerk_y = 25;
sint32 xy_max_dec_x = 26;
sint32 xy_max_dec_y = 27;
sint32 yaw_max_vel = 28;
sint32 yaw_max_acc = 29;
sint32 yaw_max_jerk = 30;
```

同时更新了生成的 `zss_cmd.pb.h/.cc`。

### 3.6 `Medusa/src/Utils/CheckParamCompliance.cpp`

新增参数注册，保证参数检查工具会保留这些键，避免面板或 `zss.ini` 缺省时被认为是不合规参数：

```text
CGotoPositionV2/UseChassisSCurve
CGotoPositionV2/ChassisSCurvePlannerDt
CGotoPositionV2/ChassisSCurveLatency
CGotoPositionV2/ChassisSCurveStopBuffer
```

## 4. 单位换算

Medusa 运动规划代码使用毫米系：

```text
位置:     mm
速度:     mm/s
加速度:   mm/s^2
jerk:     mm/s^3
```

STM32 `robot.cpp` 使用 SI 单位：

```text
速度:     m/s
加速度:   m/s^2
jerk:     m/s^3
```

protobuf 字段采用“SI 单位乘 1000”的整数格式：

```text
xy_max_acc:  m/s^2 * 1000
xy_max_dec:  m/s^2 * 1000
xy_max_jerk: m/s^3 * 1000
yaw_max_*:   rad/s^n * 1000
```

因此平动参数在数值上刚好和 Medusa 毫米系一致：

```text
7000 mm/s^2 = 7.0 m/s^2
protobuf xy_max_acc_x = 7.0 * 1000 = 7000
```

```text
1000000 mm/s^3 = 1000 m/s^3
protobuf xy_max_jerk_x = 1000 * 1000 = 1000000
```

角速度、角加速度、角 jerk 在 Medusa 中本来就是 rad 系，所以写入 protobuf 前需要显式乘以 1000。

## 5. 推荐参数

可先在 `zss.ini` 中使用以下初值：

```ini
[CGotoPositionV2]
UseChassisSCurve=true
ChassisSCurvePlannerDt=0.002
ChassisSCurveLatency=0.0166667
ChassisSCurveStopBuffer=0
MNormalAcc_New=7000
MNormalDec_New=10000
JerkLimit=1000000
RotationSpeed_New=25
RotationAcc_New=40
AngJerkLimit=200
```

参数含义：

```text
UseChassisSCurve
    新车实车启用底层 S 曲线模式。仿真和旧车自动保持原规划。

ChassisSCurvePlannerDt
    Medusa 预测底层模型时的仿真步长，建议使用底层控制周期。

ChassisSCurveLatency
    命令、网络、视觉等延迟余量。值越大，越早切到终端速度。

ChassisSCurveStopBuffer
    额外刹车距离，单位 mm。冲过目标就增大，停得过早就减小。

MNormalAcc_New / MNormalDec_New
    平动加速度/减速度限制，单位 mm/s^2，同时写入 xy_max_acc/dec。

JerkLimit
    平动 jerk，单位 mm/s^3。若底层默认为 1000 m/s^3，对应 1000000。
```

## 6. 硬件参数同步链路

当前软件已经完成：

1. protobuf 字段定义。
2. C++ protobuf 代码生成。
3. `CommandInterface` 每帧将 `zss.ini` / 面板参数写入 `Robot_Command`。
4. Athena 的 UDP_WIFI 分支通过 `Robot_Command::CopyFrom()` 保留这些字段并发送给车辆。
5. STM32 固件侧 `CM4_to_stm32_spi` 已扩展运动限制字段，`Robot::pi_decode_spi()` 会把 SPI 中的限制值转换成 SI 单位并更新 `Robot::motion_planner()` 使用的运行时参数。

还需要确认 CM4 Linux 侧代码。仓库中没有找到 CM4 侧“UDP protobuf -> SPI”的打包实现，如果实车仍然收不到参数，通常就是这一段还没有同步。

### 6.1 CM4 侧需要做的事

CM4 解析 `Robot_Command` 后，需要把新增 protobuf 字段写入发给 STM32 的 SPI 结构：

```cpp
spi.xy_max_acc[0] = cmd.xy_max_acc_x();
spi.xy_max_acc[1] = cmd.xy_max_acc_y();
spi.xy_max_dec[0] = cmd.xy_max_dec_x();
spi.xy_max_dec[1] = cmd.xy_max_dec_y();
spi.xy_max_jerk[0] = cmd.xy_max_jerk_x();
spi.xy_max_jerk[1] = cmd.xy_max_jerk_y();
spi.yaw_max_vel = cmd.yaw_max_vel();
spi.yaw_max_acc = cmd.yaw_max_acc();
spi.yaw_max_jerk = cmd.yaw_max_jerk();
```

同时 CM4 侧的 `CM4_to_stm32_spi` 必须和 STM32 固件中的结构体保持完全一致：

```cpp
int16_t xy_max_acc[2];   // m/s^2 * 1000
int16_t xy_max_dec[2];   // m/s^2 * 1000
int32_t xy_max_jerk[2];  // m/s^3 * 1000
int32_t yaw_max_vel;     // rad/s * 1000
int32_t yaw_max_acc;     // rad/s^2 * 1000
int32_t yaw_max_jerk;    // rad/s^3 * 1000
```

`SPI_LENGTH` 也要同步为 `64`。如果 CM4 侧仍然按旧的 36 字节 SPI 包发送，STM32 会把新增字段读成 0，并自动保留 `control_params.hpp` 中的默认值。

## 7. 调参流程

1. 保持 `UseChassisSCurve=false`，确认原控制链路正常。
2. 将 `MNormalAcc_New`、`MNormalDec_New`、`JerkLimit` 设置为底层真实使用值。
3. 确认硬件侧能收到并应用 protobuf 中的限制参数。
4. 单车启用 `UseChassisSCurve=true`。
5. 先测试长直线零速到点。
6. 如果冲过目标，优先增大 `ChassisSCurveLatency` 或 `ChassisSCurveStopBuffer`。
7. 如果过早刹停，减小 `ChassisSCurveLatency` 或 `ChassisSCurveStopBuffer`。
8. 到点时序稳定后，再调 `MNormalAcc_New`、`MNormalDec_New`、`JerkLimit` 提升速度。

## 8. 验证记录

新增代码曾使用 `g++ -fsyntax-only` 检查以下文件：

```text
Medusa/src/MotionControl/CMmotion.cpp
Medusa/src/MotionControl/ControlModel.cpp
Medusa/src/Strategy/skill/GotoPosition.cpp
Medusa/src/Simulator/CommandInterface.cpp
Medusa/src/Utils/CheckParamCompliance.cpp
```

完整 qmake 构建之前受限于本地缺少 Qt 模块 `qml quick gamepad`，因此没有完成全量构建。若本机 Qt 环境补齐后，建议再执行一次完整构建和实车联调。
