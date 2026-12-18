local testpos = {
    CGeoPoint:new_local(3000, 3000),
    CGeoPoint:new_local(-3000, 3000),
    CGeoPoint:new_local(-3000, -3000),
    CGeoPoint:new_local(3000, -3000),
}

--{}match before start and keep this matching
--[]match every fps
--()match when state is changed

gPlayTable.CreatePlay{

firstState = "run1",

["run1"] = {
    switch = function()
        if bufcnt(player.toTargetDist("Leader") < 10 , 5) then
            return "run2"
        end
    end,
    Leader = task.goCmuRush(testpos[1],0, _, DSS_FLAG),
    match = "{L}"
},

["run2"] = {
    switch = function()
        if bufcnt(player.toTargetDist("Leader") < 10 , 5) then
            return "run3"
        end
    end,
    Leader = task.goCmuRush(testpos[2],0, _, DSS_FLAG),
    match = "{L}"
},

["run3"] = {
    switch = function()
        if bufcnt(player.toTargetDist("Leader") < 10 , 5) then
            return "run4"
        end
    end,
    Leader = task.goCmuRush(testpos[3],0, _, DSS_FLAG),
    match = "{L}"
},

["run4"] = {
    switch = function()
        if bufcnt(player.toTargetDist("Leader") < 10 , 5) then
            return "run1"
        end
    end,
    Leader = task.goCmuRush(testpos[4],0, _, DSS_FLAG),
    match = "{L}"
},

name = "TestLongShootAndFollowupShoot",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999

}