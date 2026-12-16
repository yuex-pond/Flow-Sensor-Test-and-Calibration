import csv
import queue
import threading
import time
from pathlib import Path
import serial

SENSOR_PORT = "/dev/cu.usbmodem1301"
MOTOR_PORT = "/dev/cu.usbmodem1401"
STEPS_PER_SEC = 400
BASELINE_S = 10
SETTLE_S = 20
COLLECT_S = 60
REST_S = 20


def main():
    folder = Path(time.strftime("calibration_%Y%m%d_%H%M%S"))
    folder.mkdir()
    stop = threading.Event()
    events = queue.Queue()
    errors = queue.Queue()
    t0 = time.perf_counter()

    def now():
        return time.perf_counter() - t0

    with serial.Serial(SENSOR_PORT, 115200, timeout=0.2) as sensor, serial.Serial(
        MOTOR_PORT, 9600, timeout=0.2
    ) as motor, (folder / "sensor.csv").open("w", newline="") as sf, (
        folder / "events.csv"
    ).open(
        "w", newline=""
    ) as ef:
        sw, ew = csv.writer(sf), csv.writer(ef)
        sw.writerow(
            [
                "host_time_s",
                "time_ms",
                "flow_ul_min",
                "temp_c",
                "flags",
                "air",
                "high_flow",
            ]
        )
        ew.writerow(["host_time_s", "event", "details"])

        def log(event, details="", timestamp=None):
            ew.writerow([now() if timestamp is None else timestamp, event, details])
            ef.flush()

        def reader(port, is_sensor):
            try:
                while not stop.is_set():
                    raw = port.readline()
                    ts = now()
                    if not raw:
                        continue
                    line = raw.decode("ascii", errors="replace").strip()
                    if is_sensor:
                        try:
                            a, b, c, d, e, f = line.split(",")
                            row = [int(a), float(b), float(c), int(d), int(e), int(f)]
                        except ValueError:
                            if line.startswith("#"):
                                print("Sensor:", line)
                            continue
                        sw.writerow([ts, *row])
                        sf.flush()
                        sensor_seen.set()
                    else:
                        events.put((ts, line))
            except Exception as exc:
                errors.put(exc)

        def check():
            if not errors.empty():
                raise errors.get()

        def wait_event(prefix, timeout):
            deadline = time.monotonic() + timeout
            while time.monotonic() < deadline:
                check()
                try:
                    ts, line = events.get(timeout=0.2)
                except queue.Empty:
                    continue
                log(line.split(",")[0], line, ts)
                if line.startswith("ERROR"):
                    raise RuntimeError(line)
                if line.startswith(prefix):
                    return ts
            raise TimeoutError(prefix)

        def pause(seconds):
            deadline = time.monotonic() + seconds
            while time.monotonic() < deadline:
                check()
                time.sleep(0.05)

        sensor_seen = threading.Event()
        threads = [
            threading.Thread(target=reader, args=(sensor, True)),
            threading.Thread(target=reader, args=(motor, False)),
        ]
        for th in threads:
            th.start()
        try:
            wait_event("READY", 10)
            if not sensor_seen.wait(10):
                raise RuntimeError("No valid sensor samples")
            check()
            input(
                "Verify direction, pressure, and remaining syringe travel. Enter to start: "
            )
            log("BASELINE_START")
            pause(BASELINE_S)
            duration = SETTLE_S + COLLECT_S
            command = f"START,{STEPS_PER_SEC},{duration}"
            log("COMMAND_SENT", command)
            motor.write((command + "\n").encode())
            motor.flush()
            start = wait_event("MOTOR_START", 5)
            log(
                "COLLECTION_WINDOW_PLANNED",
                f"{start+SETTLE_S:.6f},{start+duration:.6f}",
            )
            end = wait_event("MOTOR_STOP", duration + 15)
            if end < start + duration - 0.2:
                print("Warning: motor stopped before planned window ended")
            pause(REST_S)
            log("TRIAL_END")
        finally:
            stop.set()
            for th in threads:
                th.join()
    print("Saved:", folder)


if __name__ == "__main__":
    main()
