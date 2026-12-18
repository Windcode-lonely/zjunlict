--zak temp write for tech challenge
gPlayTable.CreatePlay{

firstState = "start",
  
["start"] = {
    switch = function ()
      if cond.isGameOn() then
        return "advance"
      end
    end,
    Leader   = task.goSpeciPos(CGeoPoint:new_local(-3200, 200),player.toBallDir,flag.allow_dss),
    Special  = task.goSpeciPos(CGeoPoint:new_local(-3500, 800),player.toBallDir,flag.allow_dss),
    Assister = task.goSpeciPos(CGeoPoint:new_local(-3500, -800),player.toBallDir,flag.allow_dss),
    Middle   = task.goSpeciPos(CGeoPoint:new_local(-3800, 1050),player.toBallDir,flag.allow_dss),
    Defender = task.goSpeciPos(CGeoPoint:new_local(-3800, -1050),player.toBallDir,flag.allow_dss),
    Center   = task.goSpeciPos(CGeoPoint:new_local(-3800, 1500),player.toBallDir,flag.allow_dss),
    Breaker  = task.goSpeciPos(CGeoPoint:new_local(-3800, -1500),player.toBallDir,flag.allow_dss),
    Fronter  = task.goSpeciPos(CGeoPoint:new_local(-3800, 1700),player.toBallDir,flag.allow_dss),
    Receiver = task.goSpeciPos(CGeoPoint:new_local(-3800, -1700),player.toBallDir,flag.allow_dss),
    Tier     = task.goSpeciPos(CGeoPoint:new_local(-3200, -200),player.toBallDir,flag.allow_dss),
    Goalie   = task.penaltyGoalieV2(),
    match    = "{LSAMDCBFRT}"
},
  
["advance"] = {
    switch = function ()
      if bufcnt(true, 60) then
        return "exit"
      end
    end,
    Leader   = task.goSpeciPos(CGeoPoint:new_local(-3200, 200),player.toBallDir,flag.allow_dss),
    Special  = task.goSpeciPos(CGeoPoint:new_local(-3500, 800),player.toBallDir,flag.allow_dss),
    Assister = task.goSpeciPos(CGeoPoint:new_local(-3500, -800),player.toBallDir,flag.allow_dss),
    Middle   = task.goSpeciPos(CGeoPoint:new_local(-3800, 1050),player.toBallDir,flag.allow_dss),
    Defender = task.goSpeciPos(CGeoPoint:new_local(-3800, -1050),player.toBallDir,flag.allow_dss),
    Center   = task.goSpeciPos(CGeoPoint:new_local(-3800, 1500),player.toBallDir,flag.allow_dss),
    Breaker  = task.goSpeciPos(CGeoPoint:new_local(-3800, -1500),player.toBallDir,flag.allow_dss),
    Fronter  = task.goSpeciPos(CGeoPoint:new_local(-3800, 1700),player.toBallDir,flag.allow_dss),
    Receiver = task.goSpeciPos(CGeoPoint:new_local(-3800, -1700),player.toBallDir,flag.allow_dss),
    Tier     = task.goSpeciPos(CGeoPoint:new_local(-3200, -200),player.toBallDir,flag.allow_dss),
    Goalie   = task.zgoalie(),
    match    = "{LSAMDCBFRT}"
},
  
name = "Ref_PenaltyDef_11V11",
applicable = {
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}