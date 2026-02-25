import boto3
import random
import os

s3 = boto3.client('s3')
dynamodb = boto3.resource('dynamodb')
table = dynamodb.Table('IoTeaDevices') # Ensure this matches your DynamoDB table name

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

        # 4. Update DynamoDB (Proves your Lambda IAM role has DynamoDB write access)
        table.put_item(
            Item={
                'compartment_id': compartment_id,
                'status': mock_status,
                'confidence': mock_confidence,
                'latest_image_key': object_key
            }
        )
        print(f"Successfully updated DynamoDB for {compartment_id} with status: {mock_status}")

        return {
            'statusCode': 200,
            'body': f'Mock inference complete for {object_key}'
        }

    except Exception as e:
        print(f"Error processing event: {str(e)}")
        raise e