"""
PC Performance Monitor - send system metrics to MSPM0 e-paper display via UART.
Usage: python pc_monitor.py <COM_PORT> [baudrate]
Example: python pc_monitor.py COM3 115200
"""
import sys
import time
import ctypes
import subprocess
import serial

try:
    import psutil
except ImportError:
    print("Error: psutil not installed. Run: pip install psutil")
    sys.exit(1)


# ---- GPU usage via PowerShell Get-Counter (AMD / NVIDIA / Intel) ----
def get_gpu_usage():
    """Query GPU 3D engine utilization via PowerShell (auto-localized counter)."""
    try:
        out = subprocess.check_output(
            ['powershell', '-NoProfile', '-Command',
             "$v=(Get-Counter '\\GPU Engine(*engtype_3D)\\Utilization Percentage'"
             " -ErrorAction SilentlyContinue).CounterSamples.CookedValue;"
             "if($v -is [array]){$v -join ','}else{$v}"],
            timeout=8, stderr=subprocess.DEVNULL
        ).decode('gbk', errors='ignore').strip()
        if out:
            vals = []
            for x in out.replace('\r', '').replace('\n', '').split(','):
                try:
                    vals.append(float(x))
                except ValueError:
                    pass
            if vals:
                return max(vals)
    except Exception:
        pass
    return 0.0


# ---- Real-time FPS via DwmFlush (measures actual DWM composition rate) ----
def get_display_fps():
    """Measure real-time DWM composition FPS by counting DwmFlush returns."""
    try:
        # Prime: wait for next vblank
        ctypes.windll.dwmapi.DwmFlush()
        t0 = time.perf_counter()
        count = 0
        deadline = t0 + 0.5
        # Count frames delivered by DWM within the window
        while time.perf_counter() < deadline:
            ctypes.windll.dwmapi.DwmFlush()
            count += 1
        elapsed = time.perf_counter() - t0
        if elapsed > 0 and count > 0:
            return count / elapsed
    except Exception:
        pass
    # Fallback: static refresh rate via EnumDisplaySettings
    try:
        buf = (ctypes.c_ubyte * 220)()
        buf[68] = 0xDC
        buf[69] = 0x00
        if ctypes.windll.user32.EnumDisplaySettingsW(None, -1, buf):
            f = buf[184] | (buf[185] << 8) | (buf[186] << 16) | (buf[187] << 24)
            if f > 0:
                return float(f)
    except Exception:
        pass
    return 60.0


def collect_metrics():
    cpu = psutil.cpu_percent(interval=1)
    mem = psutil.virtual_memory().percent
    dsk = psutil.disk_usage('/').percent
    gpu = get_gpu_usage()
    fps = get_display_fps()
    return cpu, mem, dsk, gpu, fps


def format_frame(cpu, mem, dsk, gpu, fps):
    t = time.strftime("%Y-%m-%d %H:%M")
    return (f"TIME: {t}\n"
            f"CPU: {cpu:.1f}%\n"
            f"MEM: {mem:.1f}%\n"
            f"DSK: {dsk:.1f}%\n"
            f"GPU: {gpu:.1f}%\n"
            f"FPS: {fps:.0f}\n"
            f"END\n")


def main():
    if len(sys.argv) < 2:
        print("Usage: python pc_monitor.py <COM_PORT> [baudrate]")
        print("Example: python pc_monitor.py COM3 115200")
        sys.exit(1)

    port = sys.argv[1]
    baudrate = int(sys.argv[2]) if len(sys.argv) > 2 else 115200

    print(f"Opening {port} at {baudrate} baud...")
    try:
        ser = serial.Serial(port, baudrate, timeout=1)
    except serial.SerialException as e:
        print(f"Error opening serial port: {e}")
        sys.exit(1)

    print(f"Connected. Sending PC metrics every 60 seconds. "
          f"Press Ctrl+C to stop.")
    try:
        while True:
            cpu, mem, dsk, gpu, fps = collect_metrics()
            frame = format_frame(cpu, mem, dsk, gpu, fps)
            ser.write(frame.encode('ascii'))
            ser.flush()
            print(f"[{time.strftime('%H:%M:%S')}] "
                  f"CPU={cpu:.1f}% MEM={mem:.1f}% DSK={dsk:.1f}% "
                  f"GPU={gpu:.1f}% FPS={fps:.0f}")
            time.sleep(60)
    except KeyboardInterrupt:
        print("\nStopped by user.")
    finally:
        ser.close()
        print("Serial port closed.")


if __name__ == '__main__':
    main()
