local testPos  = {
    CGeoPoint:new_local(2500,1500),
    CGeoPoint:new_local(2500,-1500),
    CGeoPoint:new_local(-1000,0),
    CGeoPoint:new_local(-2000,0),
    CGeoPoint:new_local(500,0)
}
local i = 0
local power = function ()
    return function ()
        return i*20 + 20
    end
end

local kick_time = 0

gPlayTable.CreatePlay{

firstState = "run1",

["ready"] = {
  switch = function()
    if bufcnt(player.infraredOn("Kicker"),10) and ball.inOurPenaltyCheck(200)==false and ball.inTheirPenaltyCheck(200)==false and ball.inFieldCheck(200) then
      return "run1"
    end
  end,
  Kicker = task.fetchBall(testPos[1],0,0), 
  -- Kicker = task.goCmuRush(ball.pos(),math.pi/4, _, DSS_FLAG),
  match = ""
},

["run1"] = {
    switch = function()
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, 0),i)
        if ball.inOurPenaltyCheck(200) or ball.inTheirPenaltyCheck(200) or (ball.inFieldCheck(200)==false and ball.valid()) then
            return "ready"
        end
        if player.toTargetDist("Kicker")<500 then
            return "run2"
        end
    end,
    Kicker = task.goSelfPass(testPos[1], math.atan2(testPos[2]:y()-testPos[1]:y(), testPos[2]:x()-testPos[1]:x()), 0, power()),
    -- Kicker = task.goSelfPass(testPos[1], math.atan2(testPos[2]:y()-testPos[1]:y(), testPos[2]:x()-testPos[1]:x()), 0),
    match = ""
},

["run2"] = {
    switch = function()
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, 0),i)
        if ball.inOurPenaltyCheck(200) or ball.inTheirPenaltyCheck(200) or (ball.inFieldCheck(200)==false and ball.valid()) then
            return "ready"
        end
        if player.toTargetDist("Kicker")<500 then           
            i = i + 1
            return "run1"
        end
    end,
    Kicker = task.goSelfPass(testPos[2], math.atan2(testPos[1]:y()-testPos[2]:y(), testPos[1]:x()-testPos[2]:x()), 0, power()),

    match = ""
},



name = "TestWs2",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}