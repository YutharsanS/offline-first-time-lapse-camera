import { useState, useRef, useEffect } from 'react';
import untar from 'js-untar';
import * as Mp4Muxer from 'mp4-muxer';
import { useSuperResolution } from './useSuperResolution';

export const useTimelapse = () => {
    const [status, setStatus] = useState<'idle' | 'downloading' | 'extracting' | 'encoding' | 'finished' | 'error'>('idle');
    const [progress, setProgress] = useState(0);
    const [details, setDetails] = useState('');
    const [videoUrl, setVideoUrl] = useState<string | null>(null);
    
    const { upscale, isReady } = useSuperResolution();

    const processTimelapse = async (enableSR = false) => {
        setStatus('downloading');
        setProgress(0);
        setVideoUrl(null);

        try {
            console.log("Starting Timelapse Process...");

            // 1. SETUP MUXER
            const muxer = new Mp4Muxer.Muxer({
                target: new Mp4Muxer.ArrayBufferTarget(),
                video: {
                    codec: 'avc', 
                    width: 800,
                    height: 600
                },
                fastStart: 'in-memory',
            });

            // 2. SETUP ENCODER
            const videoEncoder = new VideoEncoder({
                output: (chunk, meta) => {
                    // Muxer needs the metadata (decoderConfig) to write the header
                    muxer.addVideoChunk(chunk, meta);
                },
                error: (e) => { 
                    console.error("Encoder Error:", e);
                    throw e; 
                }
            });

            const encoderConfig = {
                codec: 'avc1.42001f', // H.264 Baseline
                width: 800,
                height: 600,
                bitrate: 2_000_000, 
                framerate: 30
            };

            // Verify support
            const support = await VideoEncoder.isConfigSupported(encoderConfig);
            if (!support.supported) throw new Error("Video Config not supported");
            
            videoEncoder.configure(encoderConfig);

            // 3. DOWNLOAD
            const response = await fetch('/api/download-all');
            if (!response.ok) throw new Error("Download Failed");
            
            const reader = response.body?.getReader();
            const totalBytes = parseInt(response.headers.get('Content-Length') || '0');
            let receivedBytes = 0;
            const chunks = [];

            if (!reader) throw new Error("Stream error");

            while (true) {
                const { done, value } = await reader.read();
                if (done) break;
                chunks.push(value);
                receivedBytes += value.length;
                if (totalBytes) setProgress(Math.round((receivedBytes / totalBytes) * 20));
            }

            const tarBuffer = new Uint8Array(receivedBytes);
            let offset = 0;
            for (const chunk of chunks) {
                tarBuffer.set(chunk, offset);
                offset += chunk.length;
            }

            // 4. EXTRACT
            setStatus('extracting');
            const files = await untar(tarBuffer.buffer);
            const imageFiles = files.filter((f: any) => f.name.toLowerCase().endsWith('.jpg'));
            const totalImages = imageFiles.length;

            if (totalImages === 0) throw new Error("No JPGs found");

            // 5. ENCODE LOOP
            setStatus('encoding');
            let fileCount = 0;
            // 30 FPS = 33,333 microseconds per frame
            const FRAME_DURATION = 33333; 

            for (const file of imageFiles) {
                fileCount++;
                setProgress(20 + Math.round((fileCount / totalImages) * 80));
                setDetails(`Frame ${fileCount}/${totalImages}`);

                const imgBlob = new Blob([file.buffer], { type: 'image/jpeg' });
                let bitmap = await createImageBitmap(imgBlob);

                // SR Step
                if (enableSR && isReady) {
                    // LOG 1: Check original size
                    console.log(`[Frame ${fileCount}] Original: ${bitmap.width}x${bitmap.height}`);

                    const upscaled = await upscale(bitmap);

                    // LOG 2: Check new size
                    if (upscaled !== bitmap) {
                        console.log(`[Frame ${fileCount}] ✨ AI UPSCALED: ${upscaled.width}x${upscaled.height}`);
                        bitmap.close();
                        bitmap = upscaled;
                    } else {
                        console.log(`[Frame ${fileCount}] ⚠️ AI Skipped/Failed (Returned Original)`);
                    }
                } else {
                    console.log("No upscaling")
                }

                // Resize strict
                if (bitmap.width !== 800 || bitmap.height !== 600) {
                    const resized = await createImageBitmap(bitmap, { 
                        resizeWidth: 800, resizeHeight: 600 
                    });
                    bitmap.close();
                    bitmap = resized;
                }

                // --- FIX IS HERE ---
                const frame = new VideoFrame(bitmap, { 
                    timestamp: (fileCount - 1) * FRAME_DURATION,
                    duration: FRAME_DURATION // <--- THIS IS CRITICAL
                });

                videoEncoder.encode(frame, { keyFrame: fileCount === 1 });
                
                frame.close();
                bitmap.close();

                // UI Breather
                if (fileCount % 5 === 0) await new Promise(r => setTimeout(r, 0));
            }

            // 6. FINISH
            console.log("Flushing Encoder...");
            await videoEncoder.flush();
            console.log("Finalizing Muxer...");
            muxer.finalize();
            
            const { buffer } = muxer.target;
            const videoBlob = new Blob([buffer], { type: 'video/mp4' });
            setVideoUrl(URL.createObjectURL(videoBlob));
            setStatus('finished');

        } catch (err: any) {
            console.error(err);
            setStatus('error');
            setDetails(err.message || "Unknown Error");
        }
    };

    return { status, progress, details, videoUrl, processTimelapse };
};