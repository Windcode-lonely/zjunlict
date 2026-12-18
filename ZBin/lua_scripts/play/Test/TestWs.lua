local testPos  = {
  CGeoPoint:new_local(-4000,-3000),
  CGeoPoint:new_local(0,2000),
  CGeoPoint:new_local(1732,-1000),
  CGeoPoint:new_local(-3000,-2500),
  CGeoPoint:new_local(3000,-2500),
  CGeoPoint:new_local(-5000,-3000),
  CGeoPoint:new_local(-2000,-1000)
}

local lineMotionPos = {
  CGeoPoint:new_local(-3000, 3000),
  CGeoPoint:new_local(-2000, 3000),
  CGeoPoint:new_local(0,-3500)
}

local ballPos = CGeoPoint:new_local(700, 2000)
local startPos = CGeoPoint:new_local(500, 4000)
local startAng = math.pi/2
local circleMode =0  --可选模式编号：0：XaviTurn,2:CR7_Turn,4:AroundTurn 5:AroundTurnV2 6:XaviTurnV2
local vel = CVector:new_local(0, 0)
local maxvel=0
local time = 120
local kick_power = 4000
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
local showtime = false -- 是否显示trackline用时? (需要sudo apt install lua-socket)

local startTime = 0
local function showTime()
  -- local socket = require("socket")
  -- local currentTime = socket.gettime()
  local timeDiff = currentTime - startTime
  debugEngine:gui_debug_msg(lineMotionPos[2] + CVector:new_local(0, 200), string.format("UsedTime: %.2f", timeDiff))
end

function getPassPos()
    local rPos = function ()
        return messi:passPos()
    end
    return rPos
end

function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel() * 1.2
        end

        return messi:passVel() * 1.2
    end
    return vel
end

function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        if messi:needChip() then
            f = f + flag.chip
        end
        if messi:needKick() then
            f = f + flag.kick
        end
        return f
    end
    return flag
end

function goaliePassPos()
  local gPos = function ()
    return messi:goaliePassPos()
  end
  return gPos
end

local debugfunction1 = function ()
  debugEngine:gui_debug_line(testPos[1],testPos[2])
  debugEngine:gui_debug_line(testPos[2],testPos[3])
  debugEngine:gui_debug_line(testPos[3],testPos[1])
  debugEngine:gui_debug_x(testPos[4],1)
  debugEngine:gui_debug_x(testPos[4],1)
end

local debugfunction2 = function ()
  debugEngine:gui_debug_x(testPos[4],1)
  debugEngine:gui_debug_x(testPos[5],2)
  debugEngine:gui_debug_arc(testPos[5],100,0,360)
  debugEngine:gui_debug_arc(testPos[4],100,0,360)
end

gPlayTable.CreatePlay{

firstState = "LineMotionBack",
-- firstState = "trackLineGetBall",
-- firstState = "Chase1",
-- firstState = "circleMotionBack",
-- firstState = "testFetchBall1",

["ready"] = {
  switch = function()
  if bufcnt(player.infraredOn("Kicker"),10) and ball.inOurPenaltyCheck(200)==false and ball.inTheirPenaltyCheck(200)==false and ball.inFieldCheck(200) then
      return "Chase1"
    end
  end,
  Kicker = task.fetchBall(testPos[1],_,true), 
  -- Kicker = task.goCmuRush(ball.pos(),math.pi/4, _, DSS_FLAG),
  match = ""
},

["Chase1"] = {
  switch = function()
    if ball.inOurPenaltyCheck(200) or ball.inTheirPenaltyCheck(200) or (ball.inFieldCheck(200)==false and ball.valid()) then
      return "ready"
    end
    if player.toTargetDist("Kicker")<500 then
      return "Chase2"
    end
  end,
  Kicker = task.goChaseBall(testPos[4], math.atan2(testPos[5]:y()-testPos[4]:y(), testPos[5]:x()-testPos[4]:x()), 0),
  -- Kicker = task.goSelfPass(testPos[1], math.atan2(testPos[2]:y()-testPos[1]:y(), testPos[2]:x()-testPos[1]:x()), 0),
  match = ""
},

["Chase2"] = {
  switch = function()
    if ball.inOurPenaltyCheck(200) or ball.inTheirPenaltyCheck(200) or (ball.inFieldCheck(200)==false and ball.valid()) then
      return "ready"
    end
    if player.toTargetDist("Kicker")<500 then
      return "Chase1"
    end
  end,
  Kicker = task.goChaseBall(testPos[5], math.atan2(testPos[4]:y()-testPos[5]:y(), testPos[4]:x()-testPos[5]:x()), 0),

  match = ""
},

["Chase3"] = {
  switch = function()
    if player.toTargetDist("Kicker")<500 then
      return "Chase1"
    end
  end,
  Kicker = task.goChaseBall(testPos[3], math.atan2(testPos[1]:y()-testPos[3]:y(), testPos[1]:x()-testPos[3]:x()), 0),

  match = ""
},

["run1"] = {
  switch = function()
  debugfunction2()
    if ball.inOurPenaltyCheck(200) or ball.inTheirPenaltyCheck(200) or (ball.inFieldCheck(200)==false and ball.valid()) then
      return "ready"
    end
    if player.toTargetDist("Kicker")<500 then
      return "run2"
    end
  end,
  Kicker = task.goSelfPass(testPos[4], math.atan2(testPos[5]:y()-testPos[4]:y(), testPos[5]:x()-testPos[4]:x()), 0),
  -- Kicker = task.goSelfPass(testPos[1], math.atan2(testPos[2]:y()-testPos[1]:y(), testPos[2]:x()-testPos[1]:x()), 0),
  match = ""
},

["run2"] = {
  switch = function()
  debugfunction2()
    if ball.inOurPenaltyCheck(200) or ball.inTheirPenaltyCheck(200) or (ball.inFieldCheck(200)==false and ball.valid()) then
      return "ready"
    end
    if player.toTargetDist("Kicker")<500 then
      return "run1"
    end
  end,
  Kicker = task.goSelfPass(testPos[5], math.atan2(testPos[4]:y()-testPos[5]:y(), testPos[4]:x()-testPos[5]:x()), 0),

  match = ""
},

["testCircleMotion"] = {
  switch = function()
    if bufcnt(true,200) then
        return "circleMotionBack"
    end
  end,
  -- CR7 Turn: circleMode=2, 圆心=ball.pos(), 半径=500, 目标角度=π (朝左)
  Kicker = task.goCircleV2(ball.pos(), 500, math.pi/2, 0, circleMode),
  match = ""
},

["circleMotionBack"] = {
  switch = function()
    if bufcnt(true,200) then
        return "testCircleMotion"
    end
  end,
  -- CR7 Turn: circleMode=2, 圆心=ball.pos(), 半径=500, 目标角度=0 (朝右)
  Kicker = task.goCircleV2(ball.pos(), 500, -math.pi/3, 0, circleMode),
  match = ""
},

["testLineMotion"] = {
  switch = function()
    debugEngine:gui_debug_line(lineMotionPos[2],CGeoPoint:new_local(lineMotionPos[2]:x()-10000, lineMotionPos[2]:y()))
    if showtime then
      showTime()
    end
    if bufcnt(player.toPointDist("Kicker", lineMotionPos[2]) < 300, 200) then
      return "LineMotionBack"
    end
    -- if bufcnt(player.toPointDist("Kicker", lineMotionPos[3]) < 500, 5) then
    --     return "LineMotionBack"
    -- end
  end,
  Kicker = task.goCircleV2(lineMotionPos[2], 0, 0, 0, 3),
  -- Kicker = task.goCmuRush(lineMotionPos[2], math.pi/2), -- -1.57+1.57,_,_,_, CVector:new_local(0, 0)),
  -- Kicker = task.openSpeed(_,_,10,_,_,flag.dribble,_,_),
  match = "{K}"
},

["LineMotionBack"] = {
  switch = function()
    if bufcnt(player.toTargetDist("Kicker")<200,100) then--50) then
      if showtime then
        local socket = require("socket")
        startTime = socket.gettime()
      end
      return "testLineMotion"
    end
  end,
  Kicker = task.goCmuRush(lineMotionPos[1], 0), -- -1.57+1.57,_,_,_, CVector:new_local(0, 0)),
  -- Kicker = task.goCircleV2(lineMotionPos[1], 0, math.pi, 0, 3),
  match = "{K}"
},
["testturn2"] = {
  switch = function()
    if bufcnt(player.toTargetDist("Kicker")<200,20) then--50) then
      if showtime then
        local socket = require("socket")
        startTime = socket.gettime()
      end
      -- return "testLineMotion"
      return "testturn3"
    end
  end,
  Kicker = task.goCmuRush(lineMotionPos[1], math.pi/2), -- -1.57+1.57,_,_,_, CVector:new_local(0, 0)),
  match = "{K}"
},
["testturn3"] = {
  switch = function()
    if bufcnt(player.toTargetDist("Kicker")<200,20) then--50) then
      if showtime then
        local socket = require("socket")
        startTime = socket.gettime()
      end
      -- return "testLineMotion"
      return "testturn4"
    end
  end,
  Kicker = task.goCmuRush(lineMotionPos[1], math.pi/4*3), -- -1.57+1.57,_,_,_, CVector:new_local(0, 0)),
  match = "{K}"
},
["testturn4"] = {
  switch = function()
    if bufcnt(player.toTargetDist("Kicker")<200,100) then--50) then
      if showtime then
        local socket = require("socket")
        startTime = socket.gettime()
      end
      -- return "testLineMotion"
      return "testLineMotion"
    end
  end,
  Kicker = task.goCmuRush(lineMotionPos[1], math.pi), -- -1.57+1.57,_,_,_, CVector:new_local(0, 0)),
  match = "{K}"
},
["trackLineGetBall"] = {
  switch = function()
    if bufcnt((ball.pos()-ballPos):mod() < 300, 100) then
      return "gotoPos"
    end
  end,
  Kicker = task.fetchBall(ballPos, _, true),
  match = ""
},

["gotoPos"] = {
  switch = function()
    if bufcnt(player.toTargetDist("Kicker") < 100, 50) then
      -- if showtime then
      --   local socket = require("socket")
      --   startTime = socket.gettime()
      -- end
      return "trackBallLine"
    end
  end,
  Kicker = task.goCmuRush(startPos, startAng),
  match = ""
},

["trackBallLine"] = {
  switch = function()
    if player.kickBall("Kicker") then 
      if showtime then
        showTime()
      end
      return "trackLineGetBall"
    end
  end,
  -- Kicker = task.zget(_,_,500,flag.dribble + flag.safe + flag.rush + flag.kick),
  Kicker = task.zget(_,_,500,flag.dribble + flag.rush + flag.kick),
  match = ""
},

["testZMarking"] = {
  switch = function()
  end,
  -- Tier = task.goSelfPass(testPos[1], math.atan2(testPos[2]:y()-testPos[1]:y(), testPos[2]:x()-testPos[1]:x()), 0),
  Tier = task.zmarking("Zero",_,getAttackerNum(0)),
  -- Goalie = task.goCmuRush(testPos[1],math.pi/2, _, DSS_FLAG),
  Goalie = task.zget(),
  match = ""
},

["testZGet"] = {
  switch = function()
  end,
  Kicker = task.zget(),
  match = ""
},

["testFetchBall1"] = {
  switch = function()
    if bufcnt(player.toPointDist("Kicker", testPos[1])<200, 50) then
      return "testKick1"
    end
  end,
  Kicker = task.fetchBall(testPos[1],0,0), 
  match = ""
},

["testKick1"] = {
  switch = function()
    if player.infraredOn("Kicker")==false then
      return "testFetchBall2"
    end
  end,
  Kicker = task.zget(testPos[2],_, kick_power, flag.kick),
  match = ""
},

["testFetchBall2"] = {
  switch = function()
    if bufcnt(player.toPointDist("Kicker", testPos[2])<200, 50) then
      return "testKick2"
    end
  end,
  Kicker = task.fetchBall(testPos[2],0,0), 
  match = ""
},

["testKick2"] = {
  switch = function()
    if player.infraredOn("Kicker")==false then
      return "testFetchBall1"
    end
  end,
  Kicker = task.zget(testPos[1],_, kick_power, flag.kick),
  match = ""
},

-- ["testZfreekick"] = {
--   switch = function()
--    if (ball.velMod() > 1500) then
--      return "Wait"
--    end
--   end,
--   Kicker = task.zfreekick(testPos[1], _,_,flag.kick),
--   match = ""
-- },

["Wait"] = {
  switch = function()
    if bufcnt(1, 300) then
      return "testZfreekick"
    end
  end,
  Kicker = task.stop(),
  match = ""
},

["preGo"] = {
  switch = function()
    if player.posX("Kicker")< -500 then
      return "Chase1"
    end
  end,
  Kicker = task.goCmuRush(testPos[4], math.pi),
  match = ""
},


name = "TestWs",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}