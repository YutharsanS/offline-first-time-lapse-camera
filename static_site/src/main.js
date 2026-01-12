import untar from 'js-untar';
import { Muxer, ArrayBufferTarget } from 'mp4-muxer';

const btn = document.querySelector('#downloadBtn');
const progressContainer = document.querySelector('#progressContainer');
const progressBar = document.querySelector('#progressBar');
const statusLabel = document.querySelector('#statusLabel');
const detailsText = document.querySelector('#detailsText');
const percentLabel = document.querySelector('#percentLabel');
const videoContainer = document.querySelector('#videoContainer');
const videoPlayer = document.querySelector('#videoPlayer');
const downloadVideoBtn = document.querySelector('#downloadVideoBtn');
const createAnotherBtn = document.querySelector('#createAnotherBtn');

btn.addEventListener('click', async () => {
    btn.disabled = true;
    progressContainer.classList.add('active');
    statusLabel.innerText = "Connecting...";
    progressBar.style.width = '0%';
    
    try {
        // Check if VideoEncoder is supported
        if (typeof VideoEncoder === 'undefined') {
            throw new Error('VideoEncoder API is not supported. Please access this page via HTTPS or from localhost. You can use: ssh -L 8080:192.168.1.61:80 user@host and access via http://localhost:8080');
        }
        
        // 1. SETUP MUXER (The Container)
        const muxer = new Muxer({
            target: new ArrayBufferTarget(),
            video: {
                codec: 'avc', // Must match the encoder codec below
                width: 800,
                height: 600
            },
            fastStart: 'in-memory'
        });

        // 2. SETUP ENCODER (The Compressor)
        let encodedChunks = 0;
        let encoderError = null;
        const FRAME_DURATION = 33333; // 1/30th second in microseconds
        
        const encoder = new VideoEncoder({
            output: (chunk, meta) => {
                console.log(`Encoded chunk ${encodedChunks + 1}, type: ${chunk.type}`);
                // Copy chunk data to a Uint8Array
                const data = new Uint8Array(chunk.byteLength);
                chunk.copyTo(data);
                
                // Add chunk with explicit duration
                muxer.addVideoChunkRaw(
                    data,
                    chunk.type,
                    chunk.timestamp,
                    FRAME_DURATION,
                    meta
                );
                encodedChunks++;
            },
            error: (e) => {
                console.error("Encoder error:", e);
                encoderError = e;
            }
        });

        encoder.configure({
            codec: 'avc1.42001f', // H.264 Baseline Profile
            width: 800,
            height: 600,
            bitrate: 1_000_000, // 1 Mbps
            framerate: 30
        });
        
        console.log("Encoder state after config:", encoder.state);

        // 3. DOWNLOAD SOURCE
        // Use relative URL - works both in dev (via proxy) and production (served from ESP32)
        const response = await fetch('/api/download-all');
        if (!response.body) throw new Error("Network error");
        
        const contentLength = response.headers.get('Content-Length');
        const totalBytes = contentLength ? parseInt(contentLength, 10) : 0;
        let receivedBytes = 0;

        const reader = response.body.getReader();
        const chunks = []; 

        statusLabel.innerText = "Downloading Source...";

        while(true) {
            const { done, value } = await reader.read();
            if (done) break;
            chunks.push(value);
            receivedBytes += value.length;

            if (totalBytes > 0) {
                const percent = Math.round((receivedBytes / totalBytes) * 50); 
                progressBar.style.width = `${percent}%`;
                percentLabel.innerText = `${percent}%`;
                detailsText.innerText = `Downloaded: ${(receivedBytes / 1024 / 1024).toFixed(1)} MB`;
            }
        }

        const fullBuffer = new Uint8Array(receivedBytes);
        let offset = 0;
        for (const chunk of chunks) {
            fullBuffer.set(chunk, offset);
            offset += chunk.length;
        }

        // 4. EXTRACT
        statusLabel.innerText = "Extracting...";
        const files = await untar(fullBuffer.buffer);
        
        console.log(`Extracted ${files.length} files from tar archive`);
        console.log('File names:', files.map(f => f.name));

        // 5. ENCODE LOOP
        let fileCount = 0;
        const imageFiles = files.filter(f => f.name.toLowerCase().endsWith('.jpg'));
        const totalImages = imageFiles.length;

        console.log(`Found ${totalImages} image files to encode`);
        statusLabel.innerText = "Encoding Video...";

        for (const file of imageFiles) {
            fileCount++;
            console.log(`Processing frame ${fileCount}/${totalImages}: ${file.name}`);
            detailsText.innerText = `Frame: ${fileCount} / ${totalImages}`;
            
            const percent = 50 + Math.round((fileCount / totalImages) * 50);
            progressBar.style.width = `${percent}%`;
            percentLabel.innerText = `${percent}%`;

            const imgBlob = new Blob([file.buffer], { type: 'image/jpeg' });
            const bitmap = await createImageBitmap(imgBlob);
            
            console.log(`Bitmap created: ${bitmap.width}x${bitmap.height}`);
            
            // Resize bitmap to match encoder dimensions if needed
            const resizedBitmap = bitmap.width !== 800 || bitmap.height !== 600
                ? await createImageBitmap(bitmap, { resizeWidth: 800, resizeHeight: 600, resizeQuality: 'high' })
                : bitmap;
            
            // Create a VideoFrame from the bitmap
            // timestamp is in microseconds (1/30th of a second = 33333 microseconds)
            const frame = new VideoFrame(resizedBitmap, { 
                timestamp: (fileCount - 1) * 33333 
            });

            console.log(`Encoding frame at timestamp ${frame.timestamp}, encoder state: ${encoder.state}`);
            
            // Encode the frame with keyframe for first frame
            encoder.encode(frame, { keyFrame: fileCount === 1 });
            
            // Cleanup memory immediately
            frame.close();
            if (resizedBitmap !== bitmap) {
                resizedBitmap.close();
            }
            bitmap.close();
        }
        
        // Wait a bit for encoder to catch up
        await new Promise(resolve => setTimeout(resolve, 100));

        // 6. FINALIZE
        // Wait for all encoding to finish
        console.log(`Flushing encoder, chunks so far: ${encodedChunks}`);
        await encoder.flush();
        console.log(`After flush, total chunks: ${encodedChunks}`);
        
        // Check for encoder errors
        if (encoderError) {
            throw encoderError;
        }
        
        // Ensure at least one chunk was encoded
        if (encodedChunks === 0) {
            throw new Error("No frames were encoded - encoder may not support the configuration");
        }
        
        console.log("Finalizing muxer...");
        muxer.finalize();
        const { buffer } = muxer.target;
        
        const videoBlob = new Blob([buffer], { type: 'video/mp4' });
        const url = URL.createObjectURL(videoBlob);
        
        // Display video in player
        videoPlayer.src = url;
        videoContainer.style.display = 'block';
        progressContainer.classList.remove('active');
        btn.style.display = 'none';
        
        // Setup download button
        downloadVideoBtn.onclick = () => {
            const a = document.createElement('a');
            a.href = url;
            a.download = `timelapse-${Date.now()}.mp4`;
            a.click();
        };
        
        // Setup create another button
        createAnotherBtn.onclick = () => {
            videoContainer.style.display = 'none';
            btn.style.display = 'block';
            btn.disabled = false;
            videoPlayer.src = '';
            URL.revokeObjectURL(url);
            progressBar.style.width = '0%';
            percentLabel.innerText = '0%';
            detailsText.innerText = 'Waiting for stream...';
            statusLabel.innerText = 'Initializing...';
        };

    } catch (err) {
        console.error(err);
        statusLabel.innerText = "Error";
        statusLabel.style.color = "#ff4444";
        detailsText.innerText = err.message;
        btn.disabled = false;
    }
});