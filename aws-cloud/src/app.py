import boto3
import json
import random
import os

s3 = boto3.client('s3')
dynamodb = boto3.resource('dynamodb')
table = dynamodb.Table('IoTeaDevices') # Ensure this matches your DynamoDB table name

IOT_ENDPOINT = "https://axd7k647rbmbo-ats.iot.ap-south-1.amazonaws.com"
# initialize IoT data client
iot_client = boto3.client(
    'iot-data', 
    endpoint_url=IOT_ENDPOINT,
    region_name='ap-south-1')

def handler(event, context):
    try:
        # 1. Parse S3 Event
        bucket_name = event['Records'][0]['s3']['bucket']['name']
        object_key = event['Records'][0]['s3']['object']['key']

        # Expecting format like: trough_A/image_5.jpg
        # Fallback to a default if the format is different during testing
        if '/' in object_key:
            compartment_id = object_key.split('/')[0]
        else:
            compartment_id = "test_trough_1"

        download_path = f'/tmp/{object_key.replace("/", "_")}'

        # 2. Download the image (Proves your Lambda IAM role has S3 read access)
        print(f"Downloading {object_key} from {bucket_name}...")
        s3.download_file(bucket_name, object_key, download_path)
        print("Download successful. Simulating inference...")

        # 3. MOCK INFERENCE: Randomly pick a state instead of using YOLO
        possible_states = ["Optimal", "Under-withered", "Over-withered"]
        mock_status = random.choice(possible_states)
        mock_confidence = f"{random.randint(75, 99)}%"

        # Generate mqtt topic
        iot_topic = f"tea_factory/troughs/{compartment_id}/display"

        # 4. Update DynamoDB (Proves your Lambda IAM role has DynamoDB write access)
        table.put_item(
            Item={
                'compartment_id': compartment_id,
                'status': mock_status,
                'confidence': mock_confidence,
                'latest_image_key': object_key,
                'mqtt_topic': iot_topic
            }
        )
        print(f"Successfully updated DynamoDB for {compartment_id} with status: {mock_status}")


        # mqtt payload 
        payload = {
            "compartment_id": compartment_id,
            "status": mock_status,
            "confidence": mock_confidence
        }

        # publish the message
        response = iot_client.publish(
            topic=iot_topic,
            qos=1,
            payload=json.dumps(payload)
        )

        print(f"Successfully published message to IoT topic {iot_topic}")

        return {
            'statusCode': 200,
            'body': f'Mock inference complete for {object_key}'
        }

    except Exception as e:
        print(f"Error processing event: {str(e)}")
        raise e