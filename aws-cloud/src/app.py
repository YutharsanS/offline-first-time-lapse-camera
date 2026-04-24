import json

import albumentations as A
import boto3
import cv2
import numpy as np
import torch
from albumentations.pytorch import ToTensorV2
from model.model import create_model

# --- 1. GLOBAL INITIALIZATION ---
DEVICE = "cpu"
WEIGHTS_PATH = "/var/task/weights/best_model.pth"  # Docker path
# WEIGHTS_PATH = 'weights/best_model.pth' # Uncomment for local python testing

CLASS_NAMES = [
    "1-2 Days (T1)",
    "3-4 Days (T2 - Ideal)",
    "5-7 Days (T3)",
    "7+ Days (T4)",
]
MEAN, STD = [0.485, 0.456, 0.406], [0.229, 0.224, 0.225]

model = create_model(model_name="efficientnet_b0", num_classes=4, pretrained=False)
model.load_state_dict(torch.load(WEIGHTS_PATH, map_location=DEVICE))
model.eval()

transform = A.Compose(
    [A.Resize(300, 300), A.Normalize(mean=MEAN, std=STD), ToTensorV2()]
)

s3 = boto3.client("s3")
dynamodb = boto3.resource("dynamodb")
table = dynamodb.Table("IoTeaDevices")  # Ensure this matches your DynamoDB table name

IOT_ENDPOINT = "https://axd7k647rbmbo-ats.iot.ap-south-1.amazonaws.com"
# initialize IoT data client
iot_client = boto3.client(
    "iot-data", endpoint_url=IOT_ENDPOINT, region_name="ap-south-1"
)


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


# --- 3. AWS INFRASTRUCTURE LOGIC ---
s3_client = boto3.client("s3")


def handler(event, context):
    """Only handles AWS event parsing, S3 fetching, and API responses."""
    try:
        record = event["Records"][0]
        bucket_name = record["s3"]["bucket"]["name"]
        object_key = record["s3"]["object"]["key"]

        if "/" in object_key:
            compartment_id = object_key.split("/")[0]
        else:
            compartment_id = "test_trough_1"

        download_path = f"/tmp/{object_key.replace('/', '_')}"

        region, factory_id, trough_id = compartment_id.split("_")

        # 2. Download the image (Proves your Lambda IAM role has S3 read access)
        print(f"Downloading {object_key} from {bucket_name}...")
        s3.download_file(bucket_name, object_key, download_path)
        print("Download successful. Simulating inference...")

        # Fetch bytes from S3
        response = s3_client.get_object(Bucket=bucket_name, Key=object_key)
        image_bytes = response["Body"].read()

        # Pass bytes to the pure ML function
        result = run_inference(image_bytes)
        result["source_image"] = object_key

        status = result["status"]
        confidence = str(result["confidence_percent"])

        # Generate mqtt topic
        iot_topic = f"{region}/{factory_id}/{trough_id}"

        # 4. Update DynamoDB (Proves your Lambda IAM role has DynamoDB write access)
        table.put_item(
            Item={
                "id": compartment_id,
                "compartment_id": trough_id,
                "factory_id": factory_id,
                "company": region,
                "status": status,
                "confidence": confidence,
                "latest_image_key": object_key,
                "mqtt_topic": iot_topic,
            }
        )
        print(f"Successfully updated DynamoDB for {trough_id} with status: {status}")

        # mqtt payload
        payload = {
            "compartment_id": trough_id,
            "status": status,
            "confidence": confidence,
        }

        # publish the message
        response = iot_client.publish(
            topic=iot_topic,
            qos=1,
            payload=json.dumps(payload),
        )

        print(f"Successfully published message to IoT topic {iot_topic}")

        return {"statusCode": 200, "body": f"Mock inference complete for {object_key}"}

    except Exception as e:
        print(f"Error processing event: {str(e)}")
        raise e
