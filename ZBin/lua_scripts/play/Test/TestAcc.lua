local startPos = CGeoPoint:new_local(-param.pitchLength/2+500,-3500)
local endPos = CGeoPoint:new_local(param.pitchLength/2-500,-3500)
local maxSpeed = CGetSettings("CGotoPositionV2/MNormalSpeed", "Double")
local acc    = 3500
local maxAcc = 6500
local file = io.open("data/acc.txt", "w")
local dir = math.pi / 2

local getAcc = function()
    return acc
end

gPlayTable.CreatePlay{

firstState = "Reset",

["Reset"] = {
    switch = function()
        if bufcnt(player.pos("Leader"):dist(startPos) < 100,120) then
            file:write("Acc\t"..acc.."\n")
            return "Accelerate"
        end
    end,
    Leader = task.goCmuRush(startPos,dir, 3000),
    match = "(L)"
},

["Rawread"] = {
    switch = function()
        local cycle = vision:getCycle()
        local vel = player.rawVelMod(4)
        file:write(cycle.."\t"..vel.."\n")
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-3000), tostring(cycle).."\t"..tostring(vel))
    end,
    match = ""
},

["Accelerate"] = {
    switch = function()
        if bufcnt(math.abs(player.rawVelMod("Leader") - maxSpeed) < 500, 30) or player.pos("Leader"):dist(endPos) < 1000 then
            acc = acc + 300
            if acc > maxAcc then
                file:close()
                return "Finish"
            end
            return "GentleDecelarate"
        end
        local cycle = vision:getCycle()
        local vel = player.rawVelMod("Leader")
        file:write(cycle.."\t"..vel.."\n")
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000,-3000), tostring(cycle).."\t"..tostring(vel).."\t"..tostring(acc))
    end,
    Leader = task.goCmuRush(endPos,dir, getAcc),
    match = "(L)"
},

["GentleDecelarate"] = {
    switch = function()
        if bufcnt(player.rawVelMod("Leader") < 1000, 30) then
            return "Reset"
        end
    end,
    Leader = task.goCmuRush(endPos,dir, 3000),
    match = "(L)"
},

["Finish"] = {
    switch = function()
    end,
    Leader = task.stop(),
    match = "(L)"
},

name = "TestAcc",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}