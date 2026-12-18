gPlayTable.CreatePlay{

firstState = "initState",

["initState"] = {
    switch = function ()

    end,
    Kicker = task.zpenaltyKick(),
    match    = ""
},

name = "TestPenalty",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999
}