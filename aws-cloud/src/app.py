import json
<<<<<<< HEAD
import os
import time

import albumentations as A

# Import Greengrass IPC SDK
import awsiot.greengrasscoreipc
=======

import albumentations as A
import boto3
>>>>>>> feat/scalable-mqtt-naming-convention
import cv2
import numpy as np
import torch
from albumentations.pytorch import ToTensorV2
<<<<<<< HEAD
from awsiot.greengrasscoreipc.model import (
    JsonMessage,
    PublishMessage,
    PublishToTopicRequest,
)
=======
>>>>>>> feat/scalable-mqtt-naming-convention
from model.model import create_model

# --- 1. GLOBAL INITIALIZATION ---
DEVICE = "cpu"
<<<<<<< HEAD
# WEIGHTS_PATH = "/var/task/weights/best_model.pth"  # Docker path
WEIGHTS_PATH = "weights/best_model.pth"  # Uncomment for local python testing
=======
WEIGHTS_PATH = "/var/task/weights/best_model.pth"  # Docker path
# WEIGHTS_PATH = 'weights/best_model.pth' # Uncomment for local python testing
>>>>>>> feat/scalable-mqtt-naming-convention

CLASS_NAMES = [
    "1-2 Days (T1)",
    "3-4 Days (T2 - Ideal)",
    "5-7 Days (T3)",
    "7+ Days (T4)",
]
MEAN, STD = [0.485, 0.456, 0.406], [0.229, 0.224, 0.225]

<<<<<<< HEAD
print("Loading ML Model...")
=======
>>>>>>> feat/scalable-mqtt-naming-convention
model = create_model(model_name="efficientnet_b0", num_classes=4, pretrained=False)
model.load_state_dict(torch.load(WEIGHTS_PATH, map_location=DEVICE))
model.eval()

transform = A.Compose(
    [A.Resize(300, 300), A.Normalize(mean=MEAN, std=STD), ToTensorV2()]
)

# Connect to the local Greengrass IPC broker
try:
    ipc_client = awsiot.greengrasscoreipc.connect()
    print("successfully connected to Greengrass IPC")
except Exception as e:
    print(f"Failed to connect to IPC: {e}")
    exit(1)


# --- 2. PURE ML LOGIC (AWS-Agnostic) ---
def run_inference(image_bytes):
    """Takes raw bytes, runs inference, returns the dictionary result. No AWS code here."""
    nparr = np.frombuffer(image_bytes, np.uint8)
    image = cv2.imdecode(nparr, cv2.IMREAD_COLOR)
    if image is None:
        raise ValueError("Failed to decode image bytes")

    image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
    input_tensor = transform(image=image)["image"].unsqueeze(0).to(DEVICE)

    with torch.no_grad():
        output = model(input_tensor)
        probabilities = torch.nn.functional.softmax(output[0], dim=0)
        class_idx = torch.argmax(probabilities).item()
        confidence = probabilities[class_idx].item() * 100

        match CLASS_NAMES[class_idx]:
            case "1-2 Days (T1)":
                status = "Under-withered"
            case "3-4 Days (T2 - Ideal)":
                status = "Ideal"
            case "5-7 Days (T3)":
                status = "Over Withered"
            case _:
                status = "Fully Dried"

    return {
        "predicted_class": CLASS_NAMES[class_idx],
        "class_id": class_idx,
        "confidence_percent": round(confidence, 2),
        "status": status,
    }


def publish_results(compartment_id, topic, status, confidence):
    """Publishes the result to the local Greengrass MQTT broker."""

    payload = {
        "compartment_id": compartment_id,
        "status": status,
        "confidence": str(confidence),
        "timestamp": int(time.time()),
    }

    try:
        # Construct an IPC message
        message = PublishMessage(json_message=JsonMessage(message=payload))
        request = PublishToTopicRequest(topic=topic, publish_message=message)

        # publish locally
        operation = ipc_client.new_publish_to_topic()
        operation.activate(request)
        operation.get_response().result(timeout=5.0)
        print(f"Published to {topic} : {payload}")
    except Exception as e:
        print(f"Failed to publish message: {e}")


if __name__ == "__main__":
    IMAGE_DIR = "/app/images"
    print("Starting edge inference loop on {IMAGE_DIR}")

    # Check directory exists
    os.makedirs(IMAGE_DIR, exist_ok=True)

    # Infinite loop to keep the container active
    while True:
        try:
            # Check for any new jpg files in the shared folder
            for filename in os.listdir(IMAGE_DIR):
                if filename.lower().endswith((".jpg", ".jpeg")):
                    filepath = os.path.join(IMAGE_DIR, filename)
                    print(f"New image detected: {filename}")

                    # Read image
                    with open(filepath, "rb") as f:
                        image_bytes = f.read()

                    # We can extract compartment ID from the filename (e.g., "trough_1_12345.jpg")
                    # Or default to a test trough
                    region, factory_id, compartment_id, timestamp = filename.split("_")[
                        :4
                    ]

                    # Run inference
                    result = run_inference(image_bytes)

                    mqtt_topic = f"{region}/{factory_id}/{compartment_id}"

                    # Publish local MQTT message
                    publish_results(
                        compartment_id=compartment_id,
                        topic=mqtt_topic,
                        status=result["status"],
                        confidence=result["confidence_percent"],
                    )

                    # Clean up: Delete the file after processing so we don't process it again
                    # and save Raspberry Pi SD card space
                    os.remove(filepath)
                    print(f"Processed and deleted {filename}")

        except Exception as e:
            print(f"Error during processing loop: {e}")

        # Pause briefly to prevent the CPU from spinning at 100%
        time.sleep(1)
