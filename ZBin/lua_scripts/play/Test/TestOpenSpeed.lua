-- Open-loop command test for one robot.
-- Change TEST_MODE and the tables below to choose the command profile.
-- This play intentionally does not use task.* or any upper-level skill.

local FRAME_RATE = param.frameRate or 60

local MODE_X_ONLY = 1
local MODE_Y_ONLY = 2
local MODE_XY = 3
local MODE_X_WITH_SWEEP_DIR = 4
local MODE_SWEEP_DIR_ONLY = 5

local TEST_MODE = 1

local TRAP = {
    direction = 0,          -- translational direction in robot/local command frame, rad
    peakSpeed = 2500,       -- mm/s
    startSpeed = 0,         -- mm/s
    endSpeed = 0,           -- mm/s
    accelTime = 1.0,        -- s
    cruiseTime = 1.0,       -- s
    decelTime = 1.0,        -- s
    stopTime = 0.5,         -- s after one trapezoid, then repeat or finish
    rotSpeed = 0,           -- rad/s when useDir is false
    useDir = 0,             -- 0: rotSpeed is angular speed; 1: rotSpeed is target angle
    repeatProfile = false,  -- true: keep repeating the trapezoid
}

local DIR_SWEEP = {
    startDir = -math.pi,
    endDir = math.pi,
    period = 4.0,           -- s for one sweep from startDir to endDir
    repeatProfile = true,
}

local startCycle = -1

local function noTask()
end

local function matchPos()
    return CGeoPoint:new_local(0, 0)
end

local function keepRole()
    return {noTask, matchPos}
end

local function totalTime()
    if TEST_MODE == MODE_X_WITH_SWEEP_DIR or TEST_MODE == MODE_SWEEP_DIR_ONLY then
        return DIR_SWEEP.period
    end
    return TRAP.accelTime + TRAP.cruiseTime + TRAP.decelTime + TRAP.stopTime
end

local function resetProfile()
    startCycle = vision:getCycle()
end

local function elapsedTime()
    if startCycle < 0 then
        resetProfile()
    end

    local t = (vision:getCycle() - startCycle) / FRAME_RATE
    local repeatProfile = TRAP.repeatProfile
    if TEST_MODE == MODE_X_WITH_SWEEP_DIR or TEST_MODE == MODE_SWEEP_DIR_ONLY then
        repeatProfile = DIR_SWEEP.repeatProfile
    end

    if repeatProfile and totalTime() > 0 then
        local period = totalTime()
        t = t - math.floor(t / period) * period
    end
    return t
end

local function trapezoidSpeed()
    local t = elapsedTime()
    local v0 = TRAP.startSpeed
    local vp = TRAP.peakSpeed
    local ve = TRAP.endSpeed

    if t < TRAP.accelTime then
        if TRAP.accelTime <= 0 then
            return vp
        end
        return v0 + (vp - v0) * t / TRAP.accelTime
    end

    t = t - TRAP.accelTime
    if t < TRAP.cruiseTime then
        return vp
    end

    t = t - TRAP.cruiseTime
    if t < TRAP.decelTime then
        if TRAP.decelTime <= 0 then
            return ve
        end
        return vp + (ve - vp) * t / TRAP.decelTime
    end

    return ve
end

local function cmdVx()
    if TEST_MODE == MODE_Y_ONLY or TEST_MODE == MODE_SWEEP_DIR_ONLY then
        return 0
    end
    if TEST_MODE == MODE_XY then
        return trapezoidSpeed() * math.cos(TRAP.direction)
    end
    return trapezoidSpeed()
end

local function cmdVy()
    if TEST_MODE == MODE_Y_ONLY then
        return trapezoidSpeed()
    end
    if TEST_MODE == MODE_XY then
        return trapezoidSpeed() * math.sin(TRAP.direction)
    end
    return 0
end

local function sweepDir()
    local period = DIR_SWEEP.period
    if period <= 0 then
        return DIR_SWEEP.endDir
    end
    local ratio = elapsedTime() / period
    if ratio < 0 then
        ratio = 0
    elseif ratio > 1 then
        ratio = 1
    end
    return DIR_SWEEP.startDir + (DIR_SWEEP.endDir - DIR_SWEEP.startDir) * ratio
end

local function cmdW()
    if TEST_MODE == MODE_X_WITH_SWEEP_DIR or TEST_MODE == MODE_SWEEP_DIR_ONLY then
        return sweepDir()
    end
    return TRAP.rotSpeed
end

local function cmdUseDir()
    if TEST_MODE == MODE_X_WITH_SWEEP_DIR or TEST_MODE == MODE_SWEEP_DIR_ONLY then
        return 1
    end
    return TRAP.useDir
end

local function directSpeed(vx, vy, vw)
    local robotNum = player.num("a")
    if robotNum == nil or robotNum < 0 then
        return
    end
    CDirectSpeed(robotNum, vx, vy, vw, 0, cmdUseDir())
end

local function showDebug()
    local t = elapsedTime()
    local v = trapezoidSpeed()
    debugEngine:gui_debug_msg(
        CGeoPoint:new_local(-3000, 3000),
        string.format("mode %d t %.2f v %.0f vx %.0f vy %.0f w %.2f use %d", TEST_MODE, t, v, cmdVx(), cmdVy(), cmdW(), cmdUseDir()),
        3
    )
end

gPlayTable.CreatePlay{
    firstState = "run",

    ["run"] = {
        switch = function()
            showDebug()
            local repeatProfile = TRAP.repeatProfile
            if TEST_MODE == MODE_X_WITH_SWEEP_DIR or TEST_MODE == MODE_SWEEP_DIR_ONLY then
                repeatProfile = DIR_SWEEP.repeatProfile
            end
            if (not repeatProfile) and elapsedTime() >= totalTime() then
                directSpeed(0, 0, 0)
                return "finish"
            end
            directSpeed(cmdVx(), cmdVy(), cmdW())
        end,
        a = keepRole(),
        match = "{a}"
    },

    ["finish"] = {
        switch = function()
            directSpeed(0, 0, 0)
        end,
        a = keepRole(),
        match = "{a}"
    },

    name = "TestOpenSpeed",
    applicable = {
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
}
