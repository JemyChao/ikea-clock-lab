"""python sync_time.py --port YOUR_SERIAL_PORT [--command EYES]"""
import argparse
import time
import serial
parser=argparse.ArgumentParser()
parser.add_argument('--port',required=True,help='Your device serial port')
parser.add_argument('--command',default='AUTO')
args=parser.parse_args()
with serial.Serial(port=None,baudrate=115200,timeout=.2) as port:
    port.dtr=False;port.rts=False;port.port=args.port;port.open()
    time.sleep(.5)
    port.reset_input_buffer()
    port.write(('T '+str(int(time.time()))+'\n'+args.command+'\nSTATUS\n').encode())
    end=time.monotonic()+2
    while time.monotonic()<end:
        line=port.readline().decode('utf-8',errors='replace').strip()
        if line:print(line)
