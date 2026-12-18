-- by yys 2014-06-10
local time = 0
local ourgoal = CGeoPoint:new_local(-4500,0)
local enemy = 1
local ballPos = function ()
  return function()
    return ball.pos()+CVector:new_local(-50,0)
  end
end

local canClean = function ()
  if vision:theirPlayer(enemy):Pos():dist(ball.pos()) > 200 and vision:theirPlayer(enemy):Vel():mod() < 500 then
    return true
  end
  return false
end

-- local canShoot = function ()
--   if math.abs((CGeoPoint:new_local(-4500,0)-vision:theirPlayer(enemy):Pos()):Dir() - vision:theirPlayer(enemy):Dir()) < math.pi/10 and vision:theirPlayer(enemy):Pos():dist(ball.pos()) < 200 then
--     if 

-- end

gPlayTable.CreatePlay{

firstState = "start",

["normal"] = {
  switch = function ()

  end,
  Goalie = task.zgoalie(),
  match = ""
},

["start"] = {
  switch = function ()
    if cond.isGameOn() and ball.posX() <= 0 and canClean() then
      return "middle"
    end
  end,
  Leader   = task.goCmuRush(CGeoPoint:new_local(4000, 2500),player.toBallDir,flag.allow_dss),
  Special  = task.goCmuRush(CGeoPoint:new_local(4000, 2300),player.toBallDir,flag.allow_dss),
  Assister = task.goCmuRush(CGeoPoint:new_local(4000, -2300),player.toBallDir,flag.allow_dss),
  Middle   = task.goCmuRush(CGeoPoint:new_local(4000, 2500),player.toBallDir,flag.allow_dss),
  Defender = task.goCmuRush(CGeoPoint:new_local(4000, -2000),player.toBallDir,flag.allow_dss),
  Goalie   = task.goCmuRush(CGeoPoint:new_local(-4500, 250),player.toBallDir),
  match    = "{LASMD}"
},

["middle"] = {
  switch = function ()
    time = time + 1
    if ball.posX() <= -3000 then
      return "advance"
    end
  end,
  Leader   = task.goCmuRush(CGeoPoint:new_local(4000, 2500),player.toBallDir,flag.allow_dss),
  Special  = task.goCmuRush(CGeoPoint:new_local(4000, 2300),player.toBallDir,flag.allow_dss),
  Assister = task.goCmuRush(CGeoPoint:new_local(4000, -2300),player.toBallDir,flag.allow_dss),
  Middle   = task.goCmuRush(CGeoPoint:new_local(4000, 2500),player.toBallDir,flag.allow_dss),
  Defender = task.goCmuRush(CGeoPoint:new_local(4000, -2000),player.toBallDir,flag.allow_dss),
  Goalie   = task.goCmuRush(ballPos(),player.toBallDir,_,flag.kick+flag.chip),
  match    = "{LASMD}"
},

["back"] = {
  switch = function ()
    time = time + 1
    if ball.posY() <= -3000 then
      return "advance"
    end
  end,
  Leader   = task.goCmuRush(CGeoPoint:new_local(4000, 2500),player.toBallDir,flag.allow_dss),
  Special  = task.goCmuRush(CGeoPoint:new_local(4000, 2300),player.toBallDir,flag.allow_dss),
  Assister = task.goCmuRush(CGeoPoint:new_local(4000, -2300),player.toBallDir,flag.allow_dss),
  Middle   = task.goCmuRush(CGeoPoint:new_local(4000, 2500),player.toBallDir,flag.allow_dss),
  Defender = task.goCmuRush(CGeoPoint:new_local(4000, -2000),player.toBallDir,flag.allow_dss),
  Goalie   = task.goCmuRush(ballPos(),player.toBallDir,_,flag.kick+flag.chip),
  match    = "{LASMD}"
},

["advance"] = {
  switch = function ()
    time = time + 1
    if time > 750 then
      debugEngine:gui_debug_msg(CGeoPoint:new_local(0,0),"Time out")
      -- return "exit"
    end
  end,
  Leader   = task.goCmuRush(CGeoPoint:new_local(4000, 2500),player.toBallDir,flag.allow_dss),
  Special  = task.goCmuRush(CGeoPoint:new_local(4000, 2300),player.toBallDir,flag.allow_dss),
  Assister = task.goCmuRush(CGeoPoint:new_local(4000, -2300),player.toBallDir,flag.allow_dss),
  Middle   = task.goCmuRush(CGeoPoint:new_local(4000, 2500),player.toBallDir,flag.allow_dss),
  Defender = task.goCmuRush(CGeoPoint:new_local(4000, -2000),player.toBallDir,flag.allow_dss),
  Goalie   = task.zgoalie(),
  match    = "{LASMD}"
},

name = "Ref_PenaltyDef2020V2",
applicable = {
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}