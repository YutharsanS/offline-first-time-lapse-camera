FROM public.ecr.aws/lambda/python:3.13

# Copy requirements and install
COPY requirements.txt ${LAMBDA_TASK_ROOT}
RUN pip install -r requirements.txt

# Copy the mock application code
COPY app.py ${LAMBDA_TASK_ROOT}

# Set the CMD to your handler function
CMD [ "app.handler" ]