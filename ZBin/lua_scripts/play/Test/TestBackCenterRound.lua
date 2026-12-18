local CENTER = CGeoPoint:new_local(0, 0)
local RADIUS = 200
local BACK_CENTER_ROUND = 8
local SETUP_ANGLE = 0

local TARGET_ANGLES = {
    math.pi / 4,
    math.pi / 2,
    math.pi * 3 / 4,
    math.pi,
    -math.pi * 3 / 4,
    -math.pi / 2,
    -math.pi / 4,
    0,
}

local targetIndex = 1

local arcPoint = function(angle)
    return CENTER + CVector:new_local(math.cos(angle), math.sin(angle)) * RADIUS
end

local setupPos = arcPoint(SETUP_ANGLE)

local targetAngle = function()
    return TARGET_ANGLES[targetIndex]
end

local nextTarget = function()
    targetIndex = targetIndex + 1
    if targetIndex > #TARGET_ANGLES then
        targetIndex = 1
    end
end

local drawArc = function(targetAngle)
    local targetPos = arcPoint(targetAngle)

    debugEngine:gui_debug_x(CENTER, 3)
    debugEngine:gui_debug_arc(CENTER, RADIUS, 0, 360, 3)
    debugEngine:gui_debug_line(CENTER, setupPos, 3)
    debugEngine:gui_debug_line(CENTER, targetPos, 4)
    debugEngine:gui_debug_x(targetPos, 4)
    debugEngine:gui_debug_msg(CENTER + CVector:new_local(100, 100), "BackCenterRound zbreak-like", 3)
    debugEngine:gui_debug_msg(CENTER + CVector:new_local(100, -100), string.format("idx:%d angle:%.2f r:%d", targetIndex, targetAngle, RADIUS), 3)
end

local ARRIVE_DIST = math.max(30, RADIUS * 0.15)
local ARRIVE_DIR = math.pi / 12
local ARRIVE_RADIUS = math.max(25, RADIUS * 0.12)

local arrived = function(role, angle)
    return player.toPointDist(role, arcPoint(angle)) < ARRIVE_DIST
       and math.abs(player.toPointDist(role, CENTER) - RADIUS) < ARRIVE_RADIUS
       and math.abs(Utils.Normalize(player.dir(role) - angle)) < ARRIVE_DIR
end

gPlayTable.CreatePlay{
    firstState = "setup",

    ["setup"] = {
        switch = function()
            drawArc(targetAngle())
            if bufcnt(player.toPointDist("Kicker", setupPos) < 80 and
                      math.abs(Utils.Normalize(player.dir("Kicker") - SETUP_ANGLE)) < math.pi / 18, 10) then
                return "circle"
            end
        end,
        Kicker = task.goCmuRush(setupPos, SETUP_ANGLE, _, flag.dribbling),
        match = "{K}"
    },

    ["circle"] = {
        switch = function()
            local angle = targetAngle()
            drawArc(angle)
            if bufcnt(arrived("Kicker", angle), 12) then
                nextTarget()
            end
        end,
        Kicker = task.goCircleV2(CENTER, RADIUS, targetAngle, 0, BACK_CENTER_ROUND),
        match = "{K}"
    },

    name = "TestBackCenterRound",
    applicable = {
        exp = "a",
        a = true
    },
    attribute = "attack",
    timeout = 99999
}
