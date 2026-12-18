function FacingPass(task)
    local pa 
    local pb 

    execute = function(runner)
        if type(task.player_a) == "function" then
            pa = task.player_a()
        else
            pa = task.player_a
        end
        if type(task.player_b) == "function" then
            pb = task.player_b()
        else
            pb = task.player_b
        end
        return CFacingPass(runner, pa, pb)
    end

    matchPos = function()
		return ball.pos()
	end

    return execute, matchPos
end

gSkillTable.CreateSkill{
    name = "FacingPass",
    execute = function (self)
            print("This is in skill"..self.name)
    end
}
