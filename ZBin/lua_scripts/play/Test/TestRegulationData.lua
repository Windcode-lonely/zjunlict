local startballpos = CGeoPoint(-550, 1500)
local debug_point = CGeoPoint(-4000, 0)

local kicked = false
local failed = false
local file_name = "testregulationdata"..string.format("%s",os.date('%Y-%m-%d-%H:%M:%S'))

local face_dir = -math.pi/2

local time0 = os.clock()

local test_type = "x-ymove"

local vel_x = -200
local vel_y = 0
local kick_power = 0
local rot_vel = 0

local i = 0
local run_list = {}

local update_param = function()
    if test_type == "ymove" then
        if next(run_list) == nil then -- list is empty
            for kick_power = 1300, 6300, 1000 do
                for vel_y = 300, 900, 300 do
                    i = i + 1
                    run_list[i] = {vel_y, kick_power}
                end
            end
        end
        local len = table.getn(run_list)
        vel_y = run_list[ i % len + 1 ][1]
        kick_power = run_list[ i % len + 1 ][2]
        i = i + 1
    end
    if test_type == "x-ymove" then
        if next(run_list) == nil then -- list is empty
            for kick_power = 2300, 6300, 2000 do
                for vel_y = 300, 900, 300 do
                    for vel_x = 0, -400, -200 do
                        i = i + 1
                        run_list[i] = {vel_x, vel_y, kick_power}
                    end
                end
            end
        end
        local len = table.getn(run_list)
        vel_x = run_list[ i % len + 1 ][1]
        vel_y = run_list[ i % len + 1 ][2]
        kick_power = run_list[ i % len + 1 ][3]
        i = i + 1
    end
end

local toball_dir = function ()
    return player.toBallDir("Receiver")
end

local get_move_task = function()
    return task.openSpeed(vel_x, vel_y, face_dir, _, 1, flag.dribble)
end

local get_kick_task = function()
    return task.openSpeed(vel_x, vel_y, face_dir, _, 1, flag.dribble + flag.force_kick, _, kick_power)
end

local can_kick = function()
    return bufcnt( math.abs(player.posY("Receiver"))<100 or math.abs(player.posX("Receiver"))<100 , 3)
end

local bool2num = function(x)
    if x then return 1 end
    return 0
end

local get_data = function()
    local str = string.format(
        "num %d vel_x %d vel_y %d kp %d rot_vel %.4f | inf %d dir %.4f rotVel %.4f velX %d velY %d ballVX %d ballVY %d time %.4f", 
        player.num("Receiver"), 
        vel_x, 
        vel_y, 
        kick_power, 
        rot_vel,
        bool2num(player.infraredOn("Receiver")),
        player.dir("Receiver"), 
        player.rawRotVel("Receiver"), 
        player.vel("Receiver"):x(),
        player.vel("Receiver"):y(), 
        ball.vel():x(), 
        ball.vel():y(), 
        os.clock()-time0)
    atest.h_addtofile(file_name, str)
    debugEngine:gui_debug_msg(debug_point, str, 3)
end


gPlayTable.CreatePlay{

firstState = "init",
["init"] = {
    switch = function()
        if(bufcnt(ball.toPointDist(startballpos)<150, 10)) then
            if not failed then
                update_param()
            else
                failed = false
            end
            return "turn"
        end
    end,
    Receiver = task.fetchBall(startballpos, _, true),
    match = "[R]"
},
["turn"] = {
    switch = function()
        if(bufcnt(math.abs(player.dir("Receiver")-face_dir)<math.pi/15, 2)) then
            return "toball"
        end
    end,
    Receiver = task.openSpeed(0, -150, player.toBallDir, _, 1),
    match = "[R]"
},
["toball"] = {
    switch = function()
        if player.toBallDist("Receiver")>500 then
            failed = true
            return "init"
        end
        if(bufcnt(player.infraredOn("Receiver"), 5)) then
            return "move"
        end
    end,
    Receiver = task.openSpeed(300, 0, toball_dir, _, 1),
    match = "[R]"
},


["move"] = {
    switch = function()
        if(bufcnt(not player.infraredOn("Receiver"), 3)) then
            failed = true
            return "init"
        end
        if can_kick() then
            get_data()
            return "kick"
        end
    end,
    Receiver = get_move_task,
    match = "[R]"
},


["kick"] = {
    switch = function()
        get_data()
        if player.kickBall("Receiver") then
            kicked = true
        end
        if bufcnt(kicked, 70) then
            atest.h_addtofile(file_name, " ")
            kicked = false
            return "init"
        end
    end,
    Receiver = get_kick_task,
    match = "[R]"
},

name = "TestRegulationData",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}
