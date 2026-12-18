import socket
import struct
from unittest import result
# import library
import pandas as pd
import numpy as np
import updating_index
import time

address = ("127.0.0.1",9923)
# print(address)
server = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
server.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
# print(socket.inet_aton("0.0.0.0")+socket.inet_aton("224.5.23.2"))
# server.setsockopt(socket.IPPROTO_IP,socket.IP_ADD_MEMBERSHIP,socket.inet_aton("0.0.0.0")+socket.inet_aton("224.5.23.2"))
server.bind(address)
result_log = pd.DataFrame()
UPDATECOUNT = 0
TOTALCOUNT = 0
RECENT_GOALRATE = 0
UPDATE_GAP = 8

GLOBAL_PARAMETER_MEMORY = []

client = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
 
# 连接服务器
# host = socket.gethostname()
# print(host)
# addr = ("127.0.0.1", 9923)
address_send = ("127.0.0.1",9924)
client.connect(address_send)

ref_data = {'shootAngle':0,
    'closestEnemyDist':0,
    'refracAngle':0,
    'defDist':0,
    'Angle2Goal4FreeKick':0,
    'guardMinTime':0,
    'sectorScore':0,
    'passLineDist':0,
    'shoot_dir_sin':0,
    'shootLineDist':0,
    'Goal':0}

norm_data_up = {'shootAngle':0,
    'closestEnemyDist':0,
    'refracAngle':0,
    'defDist':0,
    'Angle2Goal4FreeKick':0,
    'guardMinTime':0,
    'sectorScore':0,
    'passLineDist':0,
    'shoot_dir_sin':0,
    'shootLineDist':0,
    'Goal':0}

norm_data_down = {'shootAngle':1,
    'closestEnemyDist':1,
    'refracAngle':1,
    'defDist':1,
    'Angle2Goal4FreeKick':1,
    'guardMinTime':1,
    'sectorScore':1,
    'passLineDist':1,
    'shoot_dir_sin':1,
    'shootLineDist':1,
    'Goal':1}

ref_data_gain = {'shootAngle':0,
    'closestEnemyDist':0,
    'refracAngle':0,
    'defDist':0,
    'Angle2Goal4FreeKick':0,
    'guardMinTime':0,
    'sectorScore':0,
    'passLineDist':0,
    'shoot_dir_sin':0,
    'shootLineDist':0,}

updated_parameters = []

# server.listen(5)

print("server start")
time = time.ctime()
while True:
    # print("server waiting")

    data, addr = server.recvfrom(2048)
    # data = client.recv(1024)
    # print(len(data))
    data = struct.unpack('<11f',data)
    a = {'shootAngle':data[0],
        'closestEnemyDist':data[1],
        'refracAngle':data[2],
        'defDist':data[3],
        'Angle2Goal4FreeKick':data[4],
        'guardMinTime':data[5],
        'sectorScore':data[6],
        'passLineDist':data[7],
        'shoot_dir_sin':data[8],
        'shootLineDist':data[9],
        'Goal':data[10]}
    if a['refracAngle'] != ref_data['refracAngle']:
        UPDATECOUNT = UPDATECOUNT+1
        TOTALCOUNT = TOTALCOUNT+1
        ref_data = a.copy()
        # result_log = result_log.append(ref_data)
        discrete_data = ref_data.copy()
        for key,value in discrete_data.items():
            if discrete_data[key]<norm_data_down[key]:
                norm_data_down[key] = discrete_data[key]
            if discrete_data[key]>norm_data_up[key]:
                norm_data_up[key] = discrete_data[key]
            if TOTALCOUNT>5 and norm_data_down[key]!=norm_data_up[key]:
                dvalue = 1/(1 - (value - norm_data_up[key])/(value+0.1 - norm_data_down[key]))
            else:
                dvalue = value
            if key != 'Goal':
                if dvalue>0.9:
                    discrete_data[key] = 'L9'
                elif dvalue>0.8:
                    discrete_data[key] = 'L8'
                elif dvalue>0.7:
                    discrete_data[key] = 'L7'
                elif dvalue>0.6:
                    discrete_data[key] = 'L6'
                elif dvalue>0.5:
                    discrete_data[key] = 'L5'
                elif dvalue>0.4:
                    discrete_data[key] = 'L4'
                elif dvalue>0.3:
                    discrete_data[key] = 'L3'
                elif dvalue>0.2:
                    discrete_data[key] = 'L2'
                elif dvalue>0.1:
                    discrete_data[key] = 'L1'
                else :
                    discrete_data[key] = 'L0'
            
        result_log = result_log.append(discrete_data,ignore_index=True)
        print(result_log)
        updated_parameters = []
        updated_parameters2 = []
        for key in discrete_data.keys():
            if key!= 'Goal':
                ref_data_gain[key] = updating_index.gain(result_log,key,'Goal')
                updated_parameters.append(str(updating_index.gain(result_log,key,'Goal')))
                updated_parameters2.append(str(updating_index.FSIG(result_log,key,'Goal')))
        GLOBAL_PARAMETER_MEMORY.append(updated_parameters2)
        if(discrete_data['Goal']>0):
            RECENT_GOALRATE = RECENT_GOALRATE+1

        if UPDATECOUNT%UPDATE_GAP==0:
            result_log.to_csv('./logs/result_log'+time)
            UPDATECOUNT = 0
            send_str  = ','.join(updated_parameters)
            send_str2 = ','.join(updated_parameters2)
            print('prev:'+send_str)
            print('now:'+send_str2)
            goal_rate = len(result_log[result_log['Goal']==1])/len(result_log)
            print("goal:",goal_rate,"recent goal:",RECENT_GOALRATE/UPDATE_GAP)
            
            parameter_txt = open("parameters.txt","a")
            parameter_txt.write(str(updated_parameters2)+"goal_rate="+str(goal_rate)+"\n")
            parameter_txt.close()
            

            # if(RECENT_GOALRATE/UPDATE_GAP - goal_rate<-0.1 and len(GLOBAL_PARAMETER_MEMORY)>2):
            #     GLOBAL_PARAMETER_MEMORY.remove(-1)
            #     send_str2 = ','.join(GLOBAL_PARAMETER_MEMORY[-1])
            client.send(send_str2.encode('utf-8'))
            RECENT_GOALRATE = 0

        print(ref_data_gain)



    
    # print(data)
    # input_Q = str(data, encoding='utf-8')
    # print(input_Q)

