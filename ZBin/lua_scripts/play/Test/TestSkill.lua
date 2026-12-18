local TARGET_DIR_VALUE = math.pi/2
local TARGET_DIR = function()
  return TARGET_DIR_VALUE
end
local startPos = CGeoPoint:new_local(-5000, -3000)
local playerPos = CGeoPoint:new_local(0, -3000)

local runPos = function()
  return function ()
    return CGeoPoint:new_local(ball.posX(),ball.posY()-400)
  end
end


gPlayTable.CreatePlay{

-- firstState = IS_YELLOW and "init" or "chase",
firstState = "init",

["init"] = {
  switch = function()
    -- if player.kickBall('a') then
    --   return "chase"
    -- end
      if player.toTargetDist("a") < 100 then
        return "chase"
      end
      debugEngine:gui_debug_msg(CGeoPoint:new_local(ball.posX()-300,ball.posY()),"runpos",3)
  end,
  -- a = task.zget(CGeoPoint:new_local(-1000,-2000),nil,3800,kickflag.kick),
  a = task.goCmuRush(CGeoPoint:new_local(2000,-3000),player.toBallDir("a"),_,_),
  -- a = task.goCmuRush(ball.pos()+Utils.Polar2Vector(100,math.pi/2)),
  match = "(a)"
},
["chase"] = {
  switch = function()
    -- if player.kickBall('a') then
    --   return "chase"
    -- end
      -- if player.toTargetDist("a") < 100 then
      --   return "chase"
      -- end
      debugEngine:gui_debug_msg(CGeoPoint:new_local(ball.posX()-300,ball.posY()),"runpos",3)
  end,
  -- a = task.zget(CGeoPoint:new_local(-1000,-2000),nil,3800,kickflag.kick),
  a = task.goCmuRush(runPos(),player.toBallDir("a"),_,_),
  -- a = task.goCmuRush(ball.pos()+Utils.Polar2Vector(100,math.pi/2)),
  match = "(a)"
},

name = "TestSkill",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}
