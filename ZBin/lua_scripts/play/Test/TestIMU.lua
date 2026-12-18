-- local TEST_MODE = "goCmuRush"
local TEST_MODE = "circleMotion"
-- local TEST_MODE = "switchMode"

-- local TEST_SCENE = "turnOnly"
-- local TEST_SCENE = "discreteTurn"
-- local TEST_SCENE = "fanSwing"
-- local TEST_SCENE = "moveAndTurn"
local TEST_SCENE = "lineMove"

local ROLE = "Kicker"
local TURN_STEP = math.pi / 2
local DISCRETE_TURN_STEP = math.pi / 180 * 90
local DISCRETE_TURN_INTERVAL = 60
local FAN_SWING_RANGE = math.pi / 180 * 30
local FAN_SWING_SPEED = math.pi / 180 * 2
local MODE_SWITCH_TARGET_DIR = math.pi / 180 * 0
local MODE_SWITCH_INTERVAL = 180
local CONTINUOUS_TURN_STEP = math.pi / 180 * 0.5
local ARRIVE_ANGLE = math.pi / 180 * 5
local ARRIVE_DIST = 1000
local HOLD_COUNT = 30
local CIRCLE_RADIUS = 1000
local CIRCLE_STYLE = 5
local CIRCLE_LINE_STYLE = 3
local GOTO_FLAG = flag.use_dir
local CIRCLE_USE_DIR = 1

local LINE_TARGETS = {
  CGeoPoint:new_local(-2600, 2500),
  CGeoPoint:new_local(-1400, -2500)
}

local MOVE_TARGETS = {
  CGeoPoint:new_local(-2400, 900),
  CGeoPoint:new_local(-1600, 900),
  CGeoPoint:new_local(-1600, -900),
  CGeoPoint:new_local(-2400, -900)
}

local baseDir = nil
local basePos = nil
local continuousTurnAngle = 0
local discreteTurnIndex = 0
local discreteTurnCounter = DISCRETE_TURN_INTERVAL
local fanSwingAngle = 0
local fanSwingDir = 1
local modeSwitchCounter = 0

local function isCircleMode()
  return TEST_MODE == "circleMotion"
end

local function isSwitchMode()
  return TEST_MODE == "switchMode"
end

local function isDiscreteTurnScene()
  return TEST_SCENE == "discreteTurn"
end

local function isFanSwingScene()
  return TEST_SCENE == "fanSwing"
end

local function isMoveAndTurnScene()
  return TEST_SCENE == "moveAndTurn"
end

local function isLineMoveScene()
  return TEST_SCENE == "lineMove"
end

local function ensureBaseDir()
  if baseDir == nil then
    baseDir = player.dir(ROLE)
  end
end

local function ensureBasePos()
  if basePos == nil then
    basePos = player.pos(ROLE)
  end
end

local function ensureBase()
  ensureBaseDir()
  ensureBasePos()
end

local function targetDir(step)
  ensureBase()
  if isSwitchMode() then
    return Utils.Normalize(MODE_SWITCH_TARGET_DIR)
  end
  if isDiscreteTurnScene() then
    return Utils.Normalize(baseDir + discreteTurnIndex * DISCRETE_TURN_STEP)
  end
  if isFanSwingScene() then
    return Utils.Normalize(baseDir + fanSwingAngle)
  end
  if TEST_SCENE == "turnOnly" then
    return Utils.Normalize(baseDir + continuousTurnAngle)
  end
  if isLineMoveScene() then
    return Utils.Normalize((LINE_TARGETS[((step - 1) % 2) + 1] - LINE_TARGETS[(step % 2) + 1]):dir())
  end
  return Utils.Normalize(baseDir + step * TURN_STEP)
end

local function updateContinuousTurn()
  if TEST_SCENE == "turnOnly" then
    continuousTurnAngle = Utils.Normalize(continuousTurnAngle + CONTINUOUS_TURN_STEP)
  end
end

local function updateDiscreteTurn()
  discreteTurnIndex = discreteTurnIndex + 1
end

local function updateDiscreteTurnByInterval()
  discreteTurnCounter = discreteTurnCounter + 1
  if discreteTurnCounter >= math.max(1, DISCRETE_TURN_INTERVAL) then
    updateDiscreteTurn()
    discreteTurnCounter = 0
  end
end

local function updateFanSwing()
  local range = math.abs(FAN_SWING_RANGE)
  local speed = math.abs(FAN_SWING_SPEED)
  if range < 1e-6 or speed < 1e-6 then
    fanSwingAngle = 0
    return
  end

  fanSwingAngle = fanSwingAngle + fanSwingDir * speed
  if fanSwingAngle > range then
    fanSwingAngle = range
    fanSwingDir = -1
  elseif fanSwingAngle < -range then
    fanSwingAngle = -range
    fanSwingDir = 1
  end
end

local function modeSwitchReady()
  modeSwitchCounter = modeSwitchCounter + 1
  if modeSwitchCounter >= math.max(1, MODE_SWITCH_INTERVAL) then
    modeSwitchCounter = 0
    return true
  end
  return false
end

local function currentPos()
  return player.pos(ROLE)
end

local function moveTarget(step)
  return MOVE_TARGETS[((step - 1) % #MOVE_TARGETS) + 1]
end

local function targetPos(step)
  if isSwitchMode() then
    return currentPos()
  end
  if isFanSwingScene() then
    return currentPos()
  end
  if isDiscreteTurnScene() then
    return currentPos()
  end
  if isLineMoveScene() then
    return LINE_TARGETS[((step - 1) % 2) + 1]
  end
  if isMoveAndTurnScene() then
    return moveTarget(step)
  end
  return currentPos()
end

local function circleCenter(step)
  local dir = targetDir(step)
  return targetPos(step) + Utils.Polar2Vector(CIRCLE_RADIUS, dir)
end

local function angleReached(step)
  return math.abs(Utils.Normalize(player.dir(ROLE) - targetDir(step))) < ARRIVE_ANGLE
end

local function targetReached(step)
  return player.pos(ROLE):dist(targetPos(step)) < ARRIVE_DIST
end

local function taskReached(step)
  if isMoveAndTurnScene() then
    return angleReached(step) and targetReached(step)
  end
  if isLineMoveScene() then
    return targetReached(step)
  end
  return angleReached(step)
end

local function showMode(step)
  local dir = targetDir(step)
  local pos = player.pos(ROLE)
  local target = targetPos(step)
  local center = circleCenter(step)
  debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 4200), "TestIMU: " .. TEST_MODE .. " / " .. TEST_SCENE)
  debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 4000), string.format("target: %.2f", dir))
  if isDiscreteTurnScene() then
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 3800), string.format("step: %.1f deg / index: %d", DISCRETE_TURN_STEP * 180 / math.pi, discreteTurnIndex))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 3600), string.format("interval: %d / count: %d", DISCRETE_TURN_INTERVAL, discreteTurnCounter))
  end
  if isFanSwingScene() then
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 3800), string.format("range: %.1f deg / speed: %.2f deg", FAN_SWING_RANGE * 180 / math.pi, FAN_SWING_SPEED * 180 / math.pi))
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 3600), string.format("offset: %.1f deg", fanSwingAngle * 180 / math.pi))
  end
  debugEngine:gui_debug_line(pos, target, 2)
  debugEngine:gui_debug_line(target, target + Utils.Polar2Vector(800, dir), 1)
  debugEngine:gui_debug_x(target, 1)
  debugEngine:gui_debug_arc(center, CIRCLE_RADIUS, 0, 360)
end

local function goCmuRushTask(step)
  return task.goCmuRush(function() return targetPos(step) end,
                        function() return targetDir(step) end,
                        _,
                        GOTO_FLAG)
end

local function circleMotionTask(step)
  if isLineMoveScene() and not isSwitchMode() then
    return task.goCircleV2(function() return targetPos(step) end,
                           CIRCLE_RADIUS,
                           function() return targetDir(step) end,
                           CIRCLE_USE_DIR,
                           CIRCLE_LINE_STYLE)
  end
  return task.goCircleV2(function() return circleCenter(step) end,
                         CIRCLE_RADIUS,
                         function() return targetDir(step) end,
                         CIRCLE_USE_DIR,
                         CIRCLE_STYLE)
end

local function rotateTask(step)
  if isFanSwingScene() then
    if isCircleMode() then
      return task.openSpeed(0,
                            0,
                            function() return targetDir(step) end,
                            _,
                            1)
    end
    return task.goCmuRush(function() return currentPos() end,
                          function() return targetDir(step) end,
                          _,
                          GOTO_FLAG,
                          _,
                          CVector:new_local(0, 0))
  end
  return isCircleMode() and circleMotionTask(step) or goCmuRushTask(step)
end

local function firstState()
  if isSwitchMode() then
    return "switchGoCmuRush"
  end
  if isFanSwingScene() then
    return "fanSwing"
  end
  if isDiscreteTurnScene() then
    return "discreteTurn"
  end
  if isLineMoveScene() then
    return "lineMoveA"
  end
  return isMoveAndTurnScene() and "moveTurn90" or "continuousTurn"
end

gPlayTable.CreatePlay{

firstState = firstState(),

["switchGoCmuRush"] = {
  switch = function()
    showMode(1)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 3800), string.format("active: goCmuRush / switch: %d/%d", modeSwitchCounter, MODE_SWITCH_INTERVAL))
    if not isSwitchMode() then
      return firstState()
    end
    if modeSwitchReady() then
      return "switchCircleMotion"
    end
  end,
  Kicker = goCmuRushTask(1),
  match = ""
},

["switchCircleMotion"] = {
  switch = function()
    showMode(1)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 3800), string.format("active: circleMotion / switch: %d/%d", modeSwitchCounter, MODE_SWITCH_INTERVAL))
    if not isSwitchMode() then
      return firstState()
    end
    if modeSwitchReady() then
      return "switchGoCmuRush"
    end
  end,
  Kicker = circleMotionTask(1),
  match = ""
},

["continuousTurn"] = {
  switch = function()
    updateContinuousTurn()
    showMode(1)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
  end,
  Kicker = rotateTask(1),
  match = ""
},

["fanSwing"] = {
  switch = function()
    updateFanSwing()
    showMode(1)
    if not isFanSwingScene() then
      return firstState()
    end
  end,
  Kicker = rotateTask(1),
  match = ""
},

["discreteTurn"] = {
  switch = function()
    updateDiscreteTurnByInterval()
    showMode(1)
    if not isDiscreteTurnScene() then
      return firstState()
    end
  end,
  Kicker = rotateTask(1),
  match = ""
},

["turn90"] = {
  switch = function()
    showMode(1)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
    return "continuousTurn"
  end,
  Kicker = rotateTask(1),
  match = ""
},

["turn180"] = {
  switch = function()
    showMode(2)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
    return "continuousTurn"
  end,
  Kicker = rotateTask(2),
  match = ""
},

["turn270"] = {
  switch = function()
    showMode(3)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
    return "continuousTurn"
  end,
  Kicker = rotateTask(3),
  match = ""
},

["turn360"] = {
  switch = function()
    showMode(4)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
    return "continuousTurn"
  end,
  Kicker = rotateTask(4),
  match = ""
},

["moveTurn90"] = {
  switch = function()
    showMode(1)
    if isLineMoveScene() then
      return "lineMoveA"
    end
    if not isMoveAndTurnScene() then
      return "continuousTurn"
    end
    if bufcnt(taskReached(1), HOLD_COUNT) then
      return "moveTurn180"
    end
  end,
  Kicker = rotateTask(1),
  match = ""
},

["moveTurn180"] = {
  switch = function()
    showMode(2)
    if isLineMoveScene() then
      return "lineMoveA"
    end
    if not isMoveAndTurnScene() then
      return "continuousTurn"
    end
    if bufcnt(taskReached(2), HOLD_COUNT) then
      return "moveTurn270"
    end
  end,
  Kicker = rotateTask(2),
  match = ""
},

["moveTurn270"] = {
  switch = function()
    showMode(3)
    if isLineMoveScene() then
      return "lineMoveA"
    end
    if not isMoveAndTurnScene() then
      return "continuousTurn"
    end
    if bufcnt(taskReached(3), HOLD_COUNT) then
      return "moveTurn360"
    end
  end,
  Kicker = rotateTask(3),
  match = ""
},

["moveTurn360"] = {
  switch = function()
    showMode(4)
    if isLineMoveScene() then
      return "lineMoveA"
    end
    if not isMoveAndTurnScene() then
      return "continuousTurn"
    end
    if bufcnt(taskReached(4), HOLD_COUNT) then
      return "moveTurn90"
    end
  end,
  Kicker = rotateTask(4),
  match = ""
},

["lineMoveA"] = {
  switch = function()
    showMode(1)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if TEST_SCENE == "turnOnly" then
      return "continuousTurn"
    end
    if bufcnt(taskReached(1), HOLD_COUNT) then
      return "lineMoveB"
    end
  end,
  Kicker = rotateTask(1),
  match = ""
},

["lineMoveB"] = {
  switch = function()
    showMode(2)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if TEST_SCENE == "turnOnly" then
      return "continuousTurn"
    end
    if bufcnt(taskReached(2), HOLD_COUNT) then
      return "lineMoveA"
    end
  end,
  Kicker = rotateTask(2),
  match = ""
},

name = "TestIMU",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}
