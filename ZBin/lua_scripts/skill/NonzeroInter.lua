function NonzeroInter(task)
    local mflag = task.flag or 0
    local mpower = task.power or 0
    local mpos = task.pos 
    matchPos = function()
		if type(task.pos) == "function" then
			mpos = task.pos()
		end
		return mpos
	end
    execute = function(runner)
        if type(task.pos) == "function" then
                mpos = task.pos(runner)
        end
        if type(task.power) == "function" then
                mpower = task.power(runner)
        end
        return CNonzeroInter(runner, mpos:x(), mpos:y(), mpower, mflag)
    end

    return execute, matchPos
end

gSkillTable.CreateSkill{
    name = "NonzeroInter",
    execute = function (self)
            print("This is in skill"..self.name)
    end
}
