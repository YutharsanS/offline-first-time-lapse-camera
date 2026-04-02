FROM python:3.12-slim

# Copy requirements and install
WORKDIR /app
COPY requirements.txt .
RUN pip install -r requirements.txt

# Copy the mock application code
COPY app.py .
COPY model/ ./model

# Copy the weights
COPY weights/best_model.pth ./weights/best_model.pth

# Entry point
CMD [ "python", "app.py" ]