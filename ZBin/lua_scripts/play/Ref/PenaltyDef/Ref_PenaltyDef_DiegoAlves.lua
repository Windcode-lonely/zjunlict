gPlayTable.CreatePlay{

firstState = "Def",

["Def"] = {
    switch = function ()

    end,
    Goalie = task.zpenaltyDef(),
    match    = "{G}"
},

name = "Ref_PenaltyDef_DiegoAlves",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999

}