# Read the T-Deck's serial log for a few seconds: python monitor.py [seconds] [port]
import sys, time, serial
secs = float(sys.argv[1]) if len(sys.argv) > 1 else 8
import glob
port = sys.argv[2] if len(sys.argv) > 2 else (sorted(glob.glob("/dev/ttyACM*")) or ["/dev/ttyACM0"])[0]
end = time.time() + secs
import glob as _g
while time.time() < end:
    try:
        with serial.Serial(port, 115200, timeout=0.2) as s:
            while time.time() < end:
                d = s.read(4096)
                if d:
                    sys.stdout.write(d.decode("utf-8", "replace"))
                    sys.stdout.flush()
    except serial.SerialException:
        time.sleep(0.3)
