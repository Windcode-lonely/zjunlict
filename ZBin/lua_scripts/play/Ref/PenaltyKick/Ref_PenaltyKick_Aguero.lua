local shoot_pos = function()
    return messinew:getShootTarget()
end

gPlayTable.CreatePlay{

firstState = "Kick",

["Kick"] = {
    switch = function ()

    end,
    Leader = task.zpenaltyKick(),
    Goalie = task.zgoalie(),
    match    = "{L}"
},

name = "Ref_PenaltyKick_Aguero",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999

}