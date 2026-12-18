-- 球速衰减测试脚本 - 用于修正球模型参数 2026.04
-- 功能：多次踢球（不同力度），记录球速衰减曲线，便于拟合球模型参数
-- 输出：每条曲线包含初速度和完整的衰减序列

-- ############## 易修改的配置参数 ##############
local STORE_DATA = true           -- 是否存储数据

-- ========== 球速测试参数 ==========
local start_power = 1000          -- 起始球速(mm/s) [可修改]
local max_power = 5000            -- 最大球速(mm/s) [可修改]
local power_step = 500            -- 球速增量步长(mm/s) [可修改]
local num_kicks = 3               -- 每个力度重复测试的次数
local FRAME_RATE = 70.0           -- 采样帧率(Hz)
local SKIP_START_FRAMES = 5      -- 起踢后丢弃前若干帧，降低出球瞬间抖动
local START_SPEED_THRESHOLD = 80  -- 曲线起点阈值(mm/s)
local STOP_SPEED_THRESHOLD = 100  -- 球停止阈值(mm/s)
local STOP_CONFIRM_FRAMES = 10    -- 连续多少帧低于停止阈值才认为停止

-- ========== 固定速度模式 ==========
local CONSTPOWER = false          -- 是否只测试单个固定速度
local const_power = 3000          -- 固定速度值(当CONSTPOWER=true时使用)

-- ========== 踢球参数 ==========
local _flag_flat = flag.kick + flag.dribble
local _flag_chip = flag.kick + flag.chip + flag.dribble
local _flag = _flag_flat          -- 平射/挑射选择：_flag_flat 或 _flag_chip

-- ############ 内部计算参数 ############
local gap = 30                    -- 加速度计算相关参数
local slidingDiv = 15             -- 滑动摩擦计算参数
local rollingDiv = 2              -- 滚动摩擦计算参数

-- ========== 固定的踢球位置配置 ==========
-- 选择3个合理的位置，减少小车移动，避免球撞墙
local fetch_position = CGeoPoint:new_local(3000, 4000)    -- 小车求球位置
local kick_positions = {
    CGeoPoint:new_local(3500, -2000),    -- 位置1: 右下
    CGeoPoint:new_local(3500, -3000),        -- 位置2: 右中（推荐）
    CGeoPoint:new_local(3500, -4000)      -- 位置3: 右上
}
local current_pos_idx = 2         -- 使用位置2（最安全）

-- ========== 状态变量 ==========
local current_power = start_power -- 当前踢球力度
local kick_count = 0              -- 当前力度已踢的次数
local vel_table = {}              -- 本次踢球的速度表
local x_table = {}                -- 本次踢球的x位置表
local y_table = {}                -- 本次踢球的y位置表

local all_curves = {}             -- 保存所有曲线数据：{初速度, 速度序列}

-- ========== 工具函数 ==========
local getTempPower = function()
    return function()
        if CONSTPOWER then
            return const_power
        end
        return current_power
    end
end

local function getKickPosition()
    return kick_positions[current_pos_idx]
end

local function getFetchPosition()
    return function()
        return fetch_position
    end
end

local function getAverage(tab)
    if getNum(tab) == 0 then return 0 end
    local sum = 0
    for _, v in ipairs(tab) do
        sum = sum + v
    end
    return sum / getNum(tab)
end

local function getBallState()
    return ball.pos(), ball.velMod()
end

local function trim_curve_data(vel_seq, x_seq, y_seq)
    local data_len = getNum(vel_seq)
    if data_len == 0 then
        return nil
    end

    local start_idx = math.min(data_len + 1, 1 + SKIP_START_FRAMES)
    while start_idx <= data_len and vel_seq[start_idx] <= START_SPEED_THRESHOLD do
        start_idx = start_idx + 1
    end

    local end_idx = data_len
    while end_idx >= start_idx and vel_seq[end_idx] <= STOP_SPEED_THRESHOLD do
        end_idx = end_idx - 1
    end

    if end_idx < start_idx then
        return nil
    end

    local trimmed_vel = {}
    local trimmed_x = {}
    local trimmed_y = {}
    for i = start_idx, end_idx do
        table.insert(trimmed_vel, vel_seq[i])
        table.insert(trimmed_x, x_seq[i])
        table.insert(trimmed_y, y_seq[i])
    end

    return {
        vel_sequence = trimmed_vel,
        x_sequence = trimmed_x,
        y_sequence = trimmed_y,
        start_idx = start_idx,
        end_idx = end_idx
    }
end

local function calculate_friction(curve)
    local rolling_friction_table = {}
    local sliding_friction_table = {}

    local vel_seq = curve.vel_sequence
    local x_seq = curve.x_sequence
    local y_seq = curve.y_sequence

    if getNum(vel_seq) < 2 * gap + 24 then
        return nil, nil
    end

    local datalen = getNum(vel_seq)
    local sldlen = math.floor(datalen / slidingDiv)
    local rollen = math.floor(datalen / rollingDiv)

    -- 计算滑动摩擦
    for i = 1, sldlen - 1 do
        local delta_x = math.sqrt(
            math.pow(x_seq[i] - x_seq[i + 1], 2) +
            math.pow(y_seq[i] - y_seq[i + 1], 2)
        )
        if delta_x > 1 then  -- 避免除以接近0的数
            local acc = (math.pow(vel_seq[i], 2) - math.pow(vel_seq[i + 1], 2)) / (2 * delta_x)
            if acc > 0 then
                table.insert(sliding_friction_table, acc)
            end
        end
    end

    -- 计算滚动摩擦
    for i = datalen - rollen + 1, datalen - 10 - gap do
        if i + gap <= datalen then
            local delta_x = math.sqrt(
                math.pow(x_seq[i] - x_seq[i + gap], 2) +
                math.pow(y_seq[i] - y_seq[i + gap], 2)
            )
            if delta_x > 1 then
                local acc = (math.pow(vel_seq[i], 2) - math.pow(vel_seq[i + gap], 2)) / (2 * delta_x)
                if acc > 0 then
                    table.insert(rolling_friction_table, acc)
                end
            end
        end
    end

    local avg_sliding = getAverage(sliding_friction_table)
    local avg_rolling = getAverage(rolling_friction_table)

    return avg_sliding, avg_rolling
end

local function save_curve_data()
    if not STORE_DATA then return end

    local curve = trim_curve_data(vel_table, x_table, y_table)
    if curve == nil then
        return
    end

    local initial_velocity = curve.vel_sequence[1]
    if initial_velocity == nil or initial_velocity < 100 then
        return
    end

    local avg_sliding, avg_rolling = calculate_friction(curve)

    table.insert(all_curves, {
        initial_vel = initial_velocity,
        frame_rate = FRAME_RATE,
        vel_sequence = curve.vel_sequence,
        x_sequence = curve.x_sequence,
        y_sequence = curve.y_sequence,
        avg_sliding = avg_sliding,
        avg_rolling = avg_rolling,
        model_sliding = avg_sliding and avg_sliding * 2 or nil,
        model_rolling = avg_rolling and avg_rolling * 2 or nil
    })

    local filename
    if IS_SIMULATION then
        filename = "data/ballDecayLog_SIM.txt"
    else
        filename = "data/ballDecayLog.txt"
    end

    local file = io.open(filename, "a")
    if file then
        local vel_str = table.concat(curve.vel_sequence, "|")
        local x_str = table.concat(curve.x_sequence, "|")
        local y_str = table.concat(curve.y_sequence, "|")
        if avg_sliding and avg_rolling then
            file:write(string.format("%d\t%d\t%.2f\t%.2f\t%.2f\t%s\t%s\t%s\n",
                initial_velocity, getNum(curve.vel_sequence), avg_sliding, avg_rolling, FRAME_RATE, vel_str, x_str, y_str))
        else
            file:write(string.format("%d\t%d\t-1\t-1\t%.2f\t%s\t%s\t%s\n",
                initial_velocity, getNum(curve.vel_sequence), FRAME_RATE, vel_str, x_str, y_str))
        end
        file:close()
    end
end

local function export_all_curves()
    if not STORE_DATA or getNum(all_curves) == 0 then
        return
    end
    
    local filename
    if IS_SIMULATION then
        filename = "data/ballCurves_SIM.lua"
    else
        filename = "data/ballCurves.lua"
    end
    
    local file = io.open(filename, "w")
    if file then
        file:write("-- 球速衰减曲线数据\n")
        file:write("-- 格式：{初速度, 速度序列表}\n\n")
        file:write("return {\n")
        
        for idx, curve in ipairs(all_curves) do
            file:write(string.format("    {\n"))
            file:write(string.format("        initial_vel = %d,\n", curve.initial_vel))
            file:write(string.format("        frame_rate = %.2f,\n", curve.frame_rate))
            file:write(string.format("        vel_sequence = {%s},\n", table.concat(curve.vel_sequence, ",")))
            file:write(string.format("        x_sequence = {%s},\n", table.concat(curve.x_sequence, ",")))
            file:write(string.format("        y_sequence = {%s},\n", table.concat(curve.y_sequence, ",")))
            if curve.avg_sliding then
                file:write(string.format("        avg_sliding = %.2f,\n", curve.avg_sliding))
                file:write(string.format("        avg_rolling = %.2f,\n", curve.avg_rolling))
                file:write(string.format("        model_sliding = %.2f,\n", curve.model_sliding))
                file:write(string.format("        model_rolling = %.2f,\n", curve.model_rolling))
            end
            file:write(string.format("    },\n"))
        end
        
        file:write("}\n")
        file:close()
    end
end

-- ========== 主流程状态机 ==========
gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
    switch = function()
        local ball2fetch = ball.pos() - fetch_position
        if bufcnt(ball2fetch:mod() < 1000, 20) then
            return "state_fetch"
        end
    end,
    a = task.fetchBall(getFetchPosition(), _, true),
    match = "(a)"
},

["state_fetch"] = {
    switch = function()
        local target_power = getTempPower()()
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-1050, -1000), 
            string.format("target ball vel.: %d mm/s", target_power), 3)
        
        if bufcnt(player.kickBall("a"), 1) then
            kick_count = kick_count + 1
            return "wait_after_kick"
        end
    end,
    a = task.zget(getKickPosition(), _, getTempPower(), _flag),
    match = "(a)"
},

["wait_after_kick"] = {
    switch = function()
        if bufcnt(true, 1) then
            return "record_speed"
        end
    end,
    a = task.stop(),
    match = "(a)"
},

["record_speed"] = {
    switch = function()
        local ball_pos, ball_speed = getBallState()
        table.insert(vel_table, ball_speed)
        table.insert(x_table, ball_pos:x())
        table.insert(y_table, ball_pos:y())

        local speed_bar = math.floor(ball_speed / 100)
        local bar_str = string.rep("█", math.min(speed_bar, 40))
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-1050, -1100),
            string.format("ball vel.: %d | %s", ball_speed, bar_str), 2)

        if bufcnt(ball_speed < STOP_SPEED_THRESHOLD, STOP_CONFIRM_FRAMES) then
            return "analyze_data"
        end
    end,
    a = task.stop(),
    match = "(a)"
},

["analyze_data"] = {
    switch = function()
        save_curve_data()

        if kick_count < num_kicks then
            return "state_back_to_fetch"
        else
            kick_count = 0
            current_power = current_power + power_step
            if current_power > max_power then
                export_all_curves()
                return "finish"
            else
                return "state_back_to_fetch"
            end
        end
    end,
    a = task.stop(),
    match = "(a)"
},

["state_back_to_fetch"] = {
    switch = function()
        vel_table = {}
        x_table = {}
        y_table = {}

        local ball2fetch = ball.pos() - fetch_position
        if bufcnt(ball2fetch:mod() < 1000, 20) then
            return "state_fetch"
        end
    end,
    a = task.fetchBall(getFetchPosition(), _, true),
    match = "(a)"
},

["finish"] = {
    switch = function()
        -- 结束状态
    end,
    a = task.stop(),
    match = "(a)"
},

name = "TestBallSpeedDecay",
applicable = {
    exp = "a",
    a = true
},

attribute = "attack",
timeout = 99999
}
