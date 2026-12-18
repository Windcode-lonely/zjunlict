function SmoothGoto(task)
    local ipos = task.pos or 0
	local ikp = task.kp or 0
	local iflag = task.kick_flag or 0
	execute = function(runner)
		if type(ikp) == "function" then
			kp = ikp()
        else
            kp = ikp
        end
		if type(ipos) == "function" then
			mpos = ipos()
        else
            mpos = ipos
        end
		if type(iflag) == "function" then
			kick_flag = iflag()
		else
			kick_flag = iflag
		end

		return CSmoothGoto(runner,mpos:x(),mpos:y(),kp,kick_flag)
	end

	matchPos = function()
		return ball.pos()
	end

	return execute, matchPos
end

gSkillTable.CreateSkill{
	name = "SmoothGoto",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}