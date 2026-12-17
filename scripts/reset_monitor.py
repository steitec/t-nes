# Hard-reset the T-Deck over USB (RTS) and print its serial log: python reset_monitor.py [seconds] [port]
import sys, time, serial
secs = float(sys.argv[1]) if len(sys.argv) > 1 else 8
port = sys.argv[2] if len(sys.argv) > 2 else "/dev/ttyACM0"
with serial.Serial(port, 115200) as s:
    s.dtr = False
    s.rts = True
    time.sleep(0.1)
    s.rts = False
sys.argv = [sys.argv[0], str(secs), port]
exec(open(__file__.replace("reset_monitor.py", "monitor.py")).read())
