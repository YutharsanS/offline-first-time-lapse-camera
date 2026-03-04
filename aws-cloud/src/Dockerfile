FROM public.ecr.aws/lambda/python:3.12

# Copy requirements and install
COPY requirements.txt ${LAMBDA_TASK_ROOT}
RUN pip install -r requirements.txt

# Copy the mock application code
COPY app.py ${LAMBDA_TASK_ROOT}
COPY model/ ${LAMBDA_TASK_ROOT}/model

# Copy the weights
COPY weights/best_model.pth ${LAMBDA_TASK_ROOT}/weights/best_model.pth

# Set the CMD to your handler function
CMD [ "app.handler" ]