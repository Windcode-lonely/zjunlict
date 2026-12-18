gPlayTable.CreatePlay{

firstState = "halt",

switch = function()
	-- return "halt"
end,

["halt"] = {
	Leader   = task.stop(),
    Receiver = task.stop(),
    Assister = task.stop(),
    Special  = task.stop(),
    Breaker  = task.stop(),
    Fronter  = task.stop(),
    Center   = task.stop(),
    Tier     = task.stop(),
    Middle   = task.stop(),
    Defender = task.stop(),   
    Goalie   = task.stop(),
	match = "(LRASBFCTMD)"
},

name = "Ref_HaltV1",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
