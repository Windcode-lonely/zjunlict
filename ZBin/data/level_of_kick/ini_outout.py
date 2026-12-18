def add_iniMsg(ini,id,A_c,chip_limits,A_f,flat_limits,A_s=[0,1]):
# def add_iniMsg(ini,id,A_c,A_k,A_s=[0,1,0]):
    if id <= 15:
        ini.write("[Robot")
        ini.write(str(id))
        ini.write("]\n")
    else:
        ini.write("[Robot")
        ini.write(str(id-16))
        ini.write("_New]\n")
    
    ini.write("CHIP_A = ")
    ini.write(str(A_c[0]))
    ini.write("\n")
    
    ini.write("CHIP_B = ")
    ini.write(str(A_c[1]))
    ini.write("\n")
    
    ini.write("CHIP_MAX = ")
    ini.write(str(chip_limits[1]))
    ini.write("\n")

    ini.write("CHIP_MIN = ")
    ini.write(str(chip_limits[0]))
    ini.write("\n")
    
    ini.write("FLAT_A = ")
    ini.write(str(A_f[0]))
    ini.write("\n")
    
    ini.write("FLAT_B = ")
    ini.write(str(A_f[1]))
    ini.write("\n")
    
    ini.write("FLAT_C = ")
    ini.write(str(A_f[2]))
    ini.write("\n")
    
    ini.write("FLAT_MAX = ")
    ini.write(str(flat_limits[1]))
    ini.write("\n")

    ini.write("FLAT_MIN = ")
    ini.write(str(flat_limits[0]))
    ini.write("\n")

    # ini.write("OPEN_SPEED = ")
    # ini.write(str(A_s[0]))
    # ini.write("\n")

    ini.write("SPEED_A = ")
    ini.write(str(A_s[0]))
    ini.write("\n")
    
    ini.write("SPEED_B = ")
    ini.write(str(A_s[1]))
    ini.write("\n")
    
    ini.write("\n")
