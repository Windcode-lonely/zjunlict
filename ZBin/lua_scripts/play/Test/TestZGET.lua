local start_pos_tb = {
  CGeoPoint:new_local(-3000,2000), --test intercept
  CGeoPoint:new_local(-1000,0), --test intercept2
  CGeoPoint:new_local(-2000,0), --test intercept3
  CGeoPoint:new_local(3000,-2100), --test touch
}
local start_pos2_tb = {
  start_pos_tb[1] + CVector(0,-1500),
  CGeoPoint:new_local(2500,2000),
  CGeoPoint:new_local(2500,-800),
  CGeoPoint:new_local(2600,0),
}
local shoot_target_tb = {
  CGeoPoint:new_local(3000,-2000),
  CGeoPoint:new_local(3000,0),
  CGeoPoint:new_local(3000,0),
  start_pos2_tb[4],
}
local shoot_vel_tb = {
  2500,
  2500,
  3500,
  2600,
}

local target_dir_tb = {
  0,
  0,
  -math.pi,
  0,
}

local type_msg = {
  "test intercept",
  "test intercept2",
  "test intercept3",
  "test touch",
}

local type = 1
function changeType()
  type = type + 1
  if type > #start_pos_tb then
    type = 1
  end
  start_pos = start_pos_tb[type]
  start_pos2 = start_pos2_tb[type]
  shoot_target = shoot_target_tb[type]
  shoot_vel = shoot_vel_tb[type]
  target_dir = target_dir_tb[type]
end

local start_pos = function ()
  return start_pos_tb[type]
end
local start_pos2 = function ()
  -- if pos2 on the line of pos1 and ball, then pos2 will be changed
  if (start_pos2_tb[type]-ball.pos()):mod() < 500 then
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-1200),"pos2 changed",3)
    local ball2medir = (start_pos2_tb[type] - ball.pos()):dir()
    return start_pos2_tb[type] + Utils.Polar2Vector(500, Utils.Normalize(ball2medir))
  else
    return start_pos2_tb[type]
  end

end
local shoot_target = function ()
  return shoot_target_tb[type]
end
local shoot_vel = function ()
  return shoot_vel_tb[type]
end
local target_dir = function ()
  return target_dir_tb[type]
end

local debug_msg = function()
  debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-1000),type_msg[type],3)
end

local fetchTask = taskmore.FETCH(start_pos)

shoot_flag = flag.dribble + flag.safe + flag.rush + flag.kick
gPlayTable.CreatePlay{

-- firstState = "testparam",
firstState = "init",

["init"] = {
  switch = function()
    debug_msg()
    -- if fetchTask.finish() then
    local p = start_pos()
    if bufcnt(player.pos("a"):dist(p) < 200, 40) then
      return "kick"
    end
  end,
  -- a = fetchTask.task,
  a = task.fetchBall(start_pos,_,true),
  b = task.goCmuRush(start_pos2,target_dir),
  match = "(ba)"
},

["kick"] = {
  switch = function()
    debug_msg()
    if player.kickBall("a") then
      return "test"
    end
  end,
  a = task.zget(shoot_target,_,shoot_vel,shoot_flag),
  b = task.continue(),
  match = "{}"
},
['fix'] = {
  switch = function()
    debug_msg()
    if bufcnt(true,10) then
      return "test"
    end
  end,
  a = task.stop(),
  b = task.continue(),
  match = "{}"
},

["test"] = {
  switch = function()
    debug_msg()
    if bufcnt(player.kickBall("b") or ball.inTheirPenaltyCheck(0) or not ball.inFieldCheck(0),1,1000) then
      changeType()
      return "init"
    end
  end,
  a = task.stop(),
  b = task.zget(_,_,4000,shoot_flag),
  -- b = task.zget(),
  match = "{}"
},

['testparam'] = {
  switch = function()
    for i = 0, param.maxPlayer - 1 do
      if player.valid(i) then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(1500,i*100),"dist(robot2ball) : " .. (player.pos(i)-ball.pos()):mod())
      end
    end
  end,
  match = ""
},

name = "TestZGET",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}
