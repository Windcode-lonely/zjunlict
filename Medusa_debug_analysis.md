# Medusa Debug信息完整分析 (Leader车附近)

## 截图概述
- **灰色E**: 车号15 (leader车)
- **黄色球**: 球的当前位置
- **多个彩色圆形**: 不同含义的球周围范围
- **文本标签**: 各种游戏状态和决策信息
- **箭头/线条**: 球的运动方向和策略路线

---

## 1. 核心文本信息 (围绕Leader车)

### 绿色文本 `forceSelfPass: 1`
**源代码**: `src/Algorithm/messidecisionnew.cpp:1598`
```cpp
GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2500, -2000), QString("forceSelfPass: %1")
    .arg(forceSelfPass).toLatin1(), COLOR_GREEN);
```
**含义**: 
- 强制执行自传动作 (自己带球后传给自己)
- 值=1表示当前被激活
- **触发条件** (第1596行): 
  - 队伍人数≤1 OR
  - Leader在特定位置且球也在该区域 OR
  - 侧边自传评分较高

---

### 橙色文本 `OurBall`
**源代码**: `src/Strategy/skill/ZAttackNew.cpp:297`
```cpp
GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), 
    "OurBall", COLOR_ORANGE);
```
**含义**: 
- 球权在我方
- 球状态为 "Our" 或 "OurHolding"
- 当前leader车拥有球权

---

### 红色文本 `ZSELFPASS`
**源代码**: `src/Strategy/skill/ZAttackNew.cpp:484`
```cpp
GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), 
    "ZSELFPASS", COLOR_RED);
```
**含义**:
- 当前执行任务模式为自传 (ZSELFPASS)
- 机制: 车号15在做自传运动，准备将球传给自己的下一个接球点
- 位置: 相对于lead车向下200mm单位

---

### 绿色 `towards Final: 0`
**源代码**: `src/Strategy/skill/SelfPass.cpp:320`
```cpp
GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 800), 
    QString("towardsFinal: %1").arg(towardsFinal).toLatin1());
```
**含义**:
- `towardsFinal` = 车体是否朝向最终目标点
- 值=0表示车体方向**不朝向最终自传位置**
- **判定条件** (SelfPass.cpp:245):
  ```cpp
  bool towardsFinal = fabs(Utils::Normalize(me2FinalDir - meDir)) < PARAM::Math::PI/2.5;
  ```
  - 需要车朝向与目标方向夹角<72°才认为朝向目标

---

### 红色 `hasGotBall: 0`
**源代码**: `src/Strategy/skill/SelfPass.cpp:317`
```cpp
GDebugEngine::Instance()->gui_debug_msg(me.Pos() + CVector(0, 200), 
    QString("hasGotBall: %1").arg(hasGotBall).toLatin1());
```
**含义**:
- **车是否已接触到球** (通过红外传感器判定)
- 值=0表示**还没有用红外传感器接触到球**
- **触发条件** (SelfPass.cpp:275):
  ```cpp
  if(fraredOn > 10) hasGotBall = true; // 红外传感器持续激活>10帧
  ```
- 重要**: 即使leader很接近球，如果红外传感器没有激活，此值仍为0

---

### 绿色/橙色文本 `HASEBALL`, `SelfPass`, `ZSELFPASS`
**含义**:
- `HASEBALL`: 可能是布尔标志，表示系统认为车已经有球
- `SelfPass`: 当前策略是自传
- `ZSELFPASS`: 更新版自传模式

---

### 蓝绿色 `leaderPos`
**源代码**: `src/Algorithm/messidecisionnew.cpp:1785`
```cpp
GDebugEngine::Instance()->gui_debug_msg(leaderPos, QString("LeaderPos").toLatin1(), COLOR_CYAN);
```
**含义**: Leader车的实时位置标签

---

### 绿色 `voidEnemy`
**可能含义**: 
- 是否需要躲避敌方车辆 (void = avoid缩写)
- 在SelfPass.cpp中有相关敌方检测 (第226-238行)

---

## 2. 圆形和几何图形

### 核心圆形结构
**源代码**: `src/Algorithm/messidecisionnew.cpp:190-191`
```cpp
smallBallRound(CGeoPoint(0, 0), 500)    // 小圆, 半径500mm
bigBallRound(CGeoPoint(0, 0), 800)      // 大圆, 半径800mm
```

**用途** (第399-422行):
1. **小圆 (500mm)**: 判断我方车是否靠近球
2. **大圆 (800mm)**: 判断敌方车是否靠近球
3. 这些圆用来确定"附近"的定义，影响截球和传球决策

### 橙色圆形 (Leader周围)
**源代码**: `src/Strategy/skill/SelfPass.cpp:307-309`
```cpp
GDebugEngine::Instance()->gui_debug_arc(me.Pos(), selfpassAvoidDist, 
    Utils::Normalize((final_pos - me.Pos()).dir() - selfpassAvoidAngle), 
    2*selfpassAvoidAngle, COLOR_ORANGE);
```
**含义**:
- **躲避敌方检测范围** (避免彩虹球时敌方干扰)
- 半径: selfpassAvoidDist = 1400mm (默认)
- 角度: ±PI/3 (±60°), 总计120°的扇形
- 用于检测敌方是否阻挡自传路线

### 蓝色线条 (从Leader出发)
**源代码**: `src/Strategy/skill/ZAttackNew.cpp:290+`
```cpp
GDebugEngine::Instance()->gui_debug_line(..., COLOR_BLUE);
```
**含义**:
- 自传策略中的躲避路径
- 显示两条避敌线: 分别向左右各60°

---

## 3. 球相关的debug信息

### 蓝色箭头 `forceSelfPass: 1`
**来自**: `src/Strategy/skill/ZAttackNew.cpp` 的selfpass躲避逻辑
**显示内容**: 球到leadership的传递路线

### 紫色/彩色圆形 (球周围多层)
**可能来源**: 
- `src/Algorithm/messidecisionnew.cpp:657-658` (Chip solver):
  ```cpp
  GDebugEngine::Instance()->gui_debug_arc(chipInterPoint, 100, 360, COLOR_PURPLE);
  GDebugEngine::Instance()->gui_debug_arc(chipInterPoint, 150, 0, 360, COLOR_PURPLE);
  ```
- 表示挑球 (Chip kick) 的拦截点区域
- 多层圆表示不同安全范围

---

## 4. 黄色表格 (右侧屏幕)

### 表格内容
**ID**: 车号 (0, 1, 2, 3...)
**INF**: 可能是红外传感器状态或信息标志
**FLA**: Flag (步进/动作标志)
**CHI**: Chip状态或参数

### 表格源代码位置
**主表格生成**: 应该在CommandInterface.cpp或visualization代码中
- 与上次分析的"下面表格"不同，这是"上面的表格"
- 显示所有在场车辆的实时状态

---

## 5. 关键gameplay逻辑梳理

### 当前游戏状态转换
```
状态1: OurBall → ballStatus = "Our" ✓
       ↓
状态2: Leader执行ZSELFPASS
       ↓
       检查条件:
       - hasGotBall: 等待红外>10帧
       - towardsFinal: 等待方向调正 (0→1)
       ↓
状态3: 执行自传动作
       - rainbow kick (如果需要避敌)
       - 或直接自传
```

### kp/cp参数分析
**为什么在没有球权时就被赋值?**
- 这些可能是**预先计算的控制参数**
- 在leader还没完全接触球时，系统已经计算好了传球或带球的最优参数
- 属于**前馈控制 (feedforward)** 的一部分

---

## 6. 数据来源总结

| 信息 | 颜色 | 源文件 | 行号 |
|------|------|--------|------|
| forceSelfPass | 绿色 | messidecisionnew.cpp | 1598 |
| OurBall | 橙色 | ZAttackNew.cpp | 297 |
| ZSELFPASS | 红色 | ZAttackNew.cpp | 484 |
| towardsFinal | 绿色 | SelfPass.cpp | 320 |
| hasGotBall | 红色 | SelfPass.cpp | 317 |
| LeaderPos | 青色 | messidecisionnew.cpp | 1785 |
| 躲避圆形 | 橙色 | SelfPass.cpp | 307-309 |
| 躲避线条 | 蓝色 | ZAttackNew.cpp | 290+ |
| 芯片拦截圆 | 紫色 | messidecisionnew.cpp | 657-658 |

---

## 7. 截图中的完整debug元素清单

### 文字标签
✅ `forceSelfPass: 1` - 强制自传激活
✅ `OurBall` - 球权状态  
✅ `towards Final: 0` - 朝向判定
✅ `SelfPass` - 策略名称
✅ `ZSELFPASS` - 任务模式
✅ `hasGotBall: 0` - 球接触状态
✅ `HASEBALL` - 球状态标志
✅ `leaderPos` - 位置标签
✅ `voidEnemy` - 敌方躲避
✅ `MultiplePos` - 其他位置标签

### 几何元素
✅ 多层同心圆 - 范围检测
✅ 橙色扇形 - 躲避范围
✅ 蓝色线条 - 躲避路径
✅ 箭头 - 运动方向

---

## 总结
截图展示了一个完整的**leader自传状态**，系统正在:
1. ✓ 识别球权状态 (OurBall)
2. ✓ 规划自传动作 (ZSELFPASS)  
3. ⏳ 等待接触确认 (hasGotBall: 0→1)
4. ⏳ 调整车体方向 (towardsFinal: 0→1)
5. ✓ 预计算控制参数 (kp/cp已准备)
