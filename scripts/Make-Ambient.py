"""Original procedural ambient soundtrack; no external samples or melodies."""
import math
import struct
import wave
import sys
from pathlib import Path

target=Path(sys.argv[1])
rate=32000
duration=24
frames=rate*duration
tau=math.tau
# The oscillator frequencies are exact loop harmonics, so the 24-second loop joins continuously.
frequencies=[55,82.5,110,164.833333,220,261.625,329.625]
harmonics=[round(f*duration) for f in frequencies]
amplitudes=[.19,.13,.11,.08,.05,.035,.025]
buf=bytearray()
for i in range(frames):
    x=tau*i/frames
    left=right=0.0
    for j,(h,a) in enumerate(zip(harmonics,amplitudes)):
        swell=.52+.28*math.cos(x*(1+j%3)+j*.9)+.12*math.sin(2*x+j)
        phase=h*x+.12*math.sin(x*(j%3+1)+j)
        v=a*swell*(math.sin(phase)+.12*math.sin(phase*2))
        pan=.13*math.sin(x+j*1.6)
        left+=v*(.7+pan)
        right+=v*(.7-pan)
    buf+=struct.pack("<hh",int(max(-1,min(1,left))*32767),int(max(-1,min(1,right))*32767))
target.parent.mkdir(parents=True,exist_ok=True)
with wave.open(str(target),"wb") as w:
    w.setnchannels(2)
    w.setsampwidth(2)
    w.setframerate(rate)
    w.writeframes(buf)
print("Created original 24-second seamless ambient loop:",target)
