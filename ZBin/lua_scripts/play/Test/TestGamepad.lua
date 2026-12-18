local needchangestate = false

gPlayTable.CreatePlay{

firstState = "play",

["play"] = {
    switch = function()
        local leader = gamepadMonitor:getLeader()
        local receiver = gamepadMonitor:getReceiver()
        gRoleNum["Leader"] = leader
        return "play"
    end,

    Leader   = task.gamepadControl(0),
    Receiver = task.zdrag(pos.getOtherPos(1)),
    Assister = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(4)),

    match = "{L}[RACF]",
},

name = "TestGamepad",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}