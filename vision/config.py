"""All the numbers and paths the eyes need. Change them here, nowhere else."""

N8RO_ROOT = r"C:\N8RO"  # fixed N8RO install path on the lab computers
SENSOR_FILE = N8RO_ROOT + r"\data\lens\n8ro\sensors\Sample Day Camera.json"

HFOV_DEG = 60.0       # how wide the camera sees. TODO: read the real value in SENSOR_FILE
TARGET_H_M = 1.75     # opponent height in metres. TODO: measure the ARDY model
PLUGIN = ("127.0.0.1", 47010)  # where the messages go
WORK_WIDTH = 640      # pictures are shrunk to this width so detection is fast
MIN_CONFIDENCE = 0.5  # raise it if the box appears on things that are not people

# Where the Lens picture is on the screen (used by --source screen). TODO: measure on Windows
REGION = {"left": 0, "top": 0, "width": 1280, "height": 720}
