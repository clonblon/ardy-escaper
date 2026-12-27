"""Escaper's eyes: find a person in the picture and tell the plugin where they are.

  python vision/detect.py              use the webcam (Mac testing)
  python vision/detect.py --source 1   use another camera
  python vision/detect.py --source walk.mp4   use a video file
Click the picture window and press Esc to quit.
"""
import argparse
import json
import math
import socket
import sys
import time

import cv2
import numpy as np

HFOV_DEG = 60.0      # how wide the camera sees. Webcam: a guess. Lens: read it from the sensor definition
TARGET_H_M = 1.75    # height of the opponent in metres. Later: measure the ARDY model
PLUGIN = ("127.0.0.1", 47010)  # where the messages go
WORK_WIDTH = 640     # pictures are shrunk to this width so detection is fast
MIN_CONFIDENCE = 0.5 # raise it if the box appears on things that are not people


def make_detector():
    if not hasattr(cv2, "HOGDescriptor"):
        sys.exit('This needs OpenCV 4. Run: pip install "opencv-python<5"')
    hog = cv2.HOGDescriptor()
    hog.setSVMDetector(cv2.HOGDescriptor_getDefaultPeopleDetector())
    return hog


def detect(hog, frame):
    """Return (message, box). box is None when nobody is seen."""
    h, w = frame.shape[:2]
    msg = {"seen": False, "timestamp": time.time()}
    boxes, weights = hog.detectMultiScale(frame, winStride=(8, 8))
    weights = np.ravel(weights)
    if len(boxes) == 0 or weights.max() < MIN_CONFIDENCE:
        return msg, None
    i = int(np.argmax(weights))
    x, y, bw, bh = (int(v) for v in boxes[i])
    f = (w / 2) / math.tan(math.radians(HFOV_DEG) / 2)
    msg.update(
        seen=True,
        bearingDeg=math.degrees(math.atan((x + bw / 2 - w / 2) / f)),  # minus = left, plus = right
        rangeM=f * TARGET_H_M / bh,
        confidence=float(weights[i]),
    )
    return msg, (x, y, bw, bh)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", default="0", help="camera number or video file")
    source = parser.parse_args().source
    cap = cv2.VideoCapture(int(source) if source.isdigit() else source)
    if not cap.isOpened():
        sys.exit("Cannot open the camera. On a Mac: System Settings > Privacy & Security > "
                 "Camera, turn on Terminal, quit Terminal, and try again.")

    hog = make_detector()
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    misses = 0
    while True:
        ok, frame = cap.read()
        if not ok:
            misses += 1
            if misses > 30:  # a camera may need a moment to wake up
                print("No more pictures from the source.")
                break
            time.sleep(0.03)
            continue
        misses = 0
        scale = WORK_WIDTH / frame.shape[1]
        frame = cv2.resize(frame, None, fx=scale, fy=scale)
        msg, box = detect(hog, frame)
        try:
            sock.sendto(json.dumps(msg).encode() + b"\n", PLUGIN)
        except OSError:
            pass  # nobody is listening yet; that is fine

        text = "nobody"
        if box:
            x, y, bw, bh = box
            cv2.rectangle(frame, (x, y), (x + bw, y + bh), (0, 0, 255), 2)
            text = f"SEEN  {msg['bearingDeg']:+.0f} deg  {msg['rangeM']:.1f} m"
        cv2.putText(frame, text, (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 0, 255), 2)
        cv2.imshow("detection", frame)
        if cv2.waitKey(1) == 27:
            break
    cap.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
