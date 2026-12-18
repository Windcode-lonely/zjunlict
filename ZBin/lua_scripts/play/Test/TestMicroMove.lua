-- Temporary play for testing the robot's minimum controllable movement.
--
-- Usage:
--   1. Select TestMicroMove as gTestPlay in Config.lua.
--   2. Choose one MOVE_COMMAND below and set ANGLE_DELTA_DEG.
--   3. Reload/restart the play. The current pose is captured as the base target.

local ROLE = "Kicker"

-- "hold", "forward", "backward", "left", or "right".
-- Directions are relative to the robot heading captured when the play starts.
local MOVE_COMMAND = "right"

-- Position step in mm.
local MOVE_STEP = 20

-- Signed angle step in degrees: positive is counter-clockwise.
-- Set this to 0 for translation only; set MOVE_COMMAND to "hold" for turn only.
local ANGLE_DELTA_DEG = 0

-- use_dir makes the motion skill follow the requested target angle.
local MOVE_FLAG = flag.use_dir

local basePos = nil
local baseDir = nil
local targetPos = nil
local targetDir = nil

local COMMAND_ANGLE = {
    hold = nil,
    forward = 0,
    backward = math.pi,
    left = math.pi / 2,
    right = -math.pi / 2,
}

local function initializeTarget()
    if targetPos ~= nil then
        return true
    end

    -- RunPlay calls state.switch before role matching. Never capture the pose
    -- until this play has matched ROLE to a valid robot.
    local robotNum = gRoleNum[ROLE]
    if robotNum == nil or robotNum < 0 or not player.valid(robotNum) then
        return false
    end

    local currentPos = player.pos(robotNum)
    local fieldHalfLength = param.pitchLength / 2
    local fieldHalfWidth = param.pitchWidth / 2
    if math.abs(currentPos:x()) > fieldHalfLength + 500 or
       math.abs(currentPos:y()) > fieldHalfWidth + 500 then
        print(string.format(
            "TestMicroMove: reject invalid pose (%.1f, %.1f)",
            currentPos:x(), currentPos:y()))
        return false
    end

    basePos = CGeoPoint:new_local(currentPos:x(), currentPos:y())
    baseDir = player.dir(robotNum)

    local moveAngle = COMMAND_ANGLE[MOVE_COMMAND]
    if MOVE_COMMAND ~= "hold" and moveAngle == nil then
        print("TestMicroMove: invalid MOVE_COMMAND, using hold")
        moveAngle = nil
    end

    if moveAngle == nil then
        targetPos = CGeoPoint:new_local(basePos:x(), basePos:y())
    else
        targetPos = basePos + Utils.Polar2Vector(MOVE_STEP, baseDir + moveAngle)
    end

    -- A micro-motion test must never generate a target outside the field.
    local fieldMargin = 100
    targetPos = CGeoPoint:new_local(
        math.max(-fieldHalfLength + fieldMargin,
                 math.min(fieldHalfLength - fieldMargin, targetPos:x())),
        math.max(-fieldHalfWidth + fieldMargin,
                 math.min(fieldHalfWidth - fieldMargin, targetPos:y())))

    targetDir = Utils.Normalize(baseDir + ANGLE_DELTA_DEG * math.pi / 180)
    print(string.format(
        "TestMicroMove: %s %.1f mm, angle %+.2f deg, target (%.1f, %.1f)",
        MOVE_COMMAND, MOVE_STEP, ANGLE_DELTA_DEG, targetPos:x(), targetPos:y()))
    return true
end

local function getTargetPos()
    return targetPos
end

local function getTargetDir()
    return targetDir
end

local function showDebugInfo()
    debugEngine:gui_debug_x(basePos, 2)
    debugEngine:gui_debug_x(targetPos, 1)
    debugEngine:gui_debug_line(basePos, targetPos, 2)
    debugEngine:gui_debug_line(
        targetPos,
        targetPos + Utils.Polar2Vector(300, targetDir),
        1)
    debugEngine:gui_debug_msg(
        targetPos + CVector:new_local(100, 100),
        string.format("%s %.1fmm / %+.2fdeg",
                      MOVE_COMMAND, MOVE_STEP, ANGLE_DELTA_DEG))
end

gPlayTable.CreatePlay{
    firstState = "capturePose",

    ["capturePose"] = {
        switch = function()
            if initializeTarget() then
                return "microMove"
            end
        end,
        -- Keep the selected robot stopped while role matching and vision data
        -- become valid. This prevents an invalid sentinel pose being commanded.
        Kicker = task.stop(),
        match = "[K]"
    },

    ["microMove"] = {
        switch = function()
            showDebugInfo()
        end,
        Kicker = task.goCmuRush(getTargetPos, getTargetDir, _, MOVE_FLAG),
        match = "[K]"
    },

    name = "TestMicroMove",
    applicable = {
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
}
