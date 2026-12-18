gPlayTable.CreatePlay{

    firstState = "start",
    
    ["start"] = {
      switch = function ()
        if cond.isGameOn() then
          return "advance"
        end
      end,
      Leader   = task.goSpeciPos(CGeoPoint:new_local(3000, 0),player.toBallDir,flag.allow_dss),
      Special  = task.goSpeciPos(CGeoPoint:new_local(-3500, 800),player.toBallDir,flag.allow_dss),
      Assister = task.goSpeciPos(CGeoPoint:new_local(-3500, -800),player.toBallDir,flag.allow_dss),
      Middle   = task.goSpeciPos(CGeoPoint:new_local(-3800, 1050),player.toBallDir,flag.allow_dss),
      Defender = task.goSpeciPos(CGeoPoint:new_local(-3800, -1050),player.toBallDir,flag.allow_dss),
      a = task.goSpeciPos(CGeoPoint:new_local(2000, 2000),player.toBallDir,flag.allow_dss),
      b = task.goSpeciPos(CGeoPoint:new_local(2000, -2000),player.toBallDir,flag.allow_dss),
      Goalie   = task.penaltyGoalieV2(),
      match    = "{LASMDab}"
    },
    
    ["advance"] = {
      switch = function ()
        if bufcnt(true, 60) then
          return "exit"
        end
      end,
      Leader   = task.goSpeciPos(CGeoPoint:new_local(3000, 0),player.toBallDir,flag.allow_dss),
      Special  = task.goSpeciPos(CGeoPoint:new_local(-3500, 800),player.toBallDir,flag.allow_dss),
      Assister = task.goSpeciPos(CGeoPoint:new_local(-3500, -800),player.toBallDir,flag.allow_dss),
      Middle   = task.goSpeciPos(CGeoPoint:new_local(-3800, 1050),player.toBallDir,flag.allow_dss),
      Defender = task.goSpeciPos(CGeoPoint:new_local(-3800, -1050),player.toBallDir,flag.allow_dss),
      a = task.goSpeciPos(CGeoPoint:new_local(2000, 2000),player.toBallDir,flag.allow_dss),
      b = task.goSpeciPos(CGeoPoint:new_local(2000, -2000),player.toBallDir,flag.allow_dss),
      Goalie   = task.zgoalie(),
      match    = "{LASMDab}"
    },
    
    name = "Ref_PenaltyDefV1_8V8",
    applicable = {
      exp = "a",
      a = true
    },
    attribute = "attack",
    timeout = 99999
    }