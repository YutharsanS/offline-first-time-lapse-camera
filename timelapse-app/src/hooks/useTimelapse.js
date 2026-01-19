import { useState, useRef } from "react";
import untar from 'js-untar';
import { Muxer, ArrayBufferTarget } from 'mp4-muxer';

export const useTimelapse = () => {
    // for video encoding progress
    const [status, setStatus] = useState('idle');
    const [progress, setProgress] = useState(0);
    const [details, setDetails] = useState('');
    const [videoUrl, setVideoUrl] = useState(null);
    const [error, setError] = useState(null);

    // userefs for not triggering re-renders
    const muxerRef = useRef(null);
    const encoderRef = useRef(null);

    const generateTimelapse = async () => {
        setStatus('downloading');
        setProgress(0);
        setError(null);
        setVideoUrl(null);
    

        try {
            // support check - happens with static served applications
            if (typeof VideoEncoder === 'undefined') {
                throw new Error('VideoEncoder API not supprted. Use HTTPS or localhost.');
            }

            // muxer setup - for holding the encoded chunks
            muxerRef.current = new Muxer({
                target: new ArrayBufferTarget(), 
                video: { codec: 'avc', width: 800, height: 600 },
                fastStart: 'in-memory'
            })

            // frme duratin for encodings
            const frameDuration = 33333;

            // encoder setup
            let encodedChunks = 0;
            encoderRef.current = new VideoEncoder({
                output: (chunk, meta) => {
                    const data = new Uint8Array(chunk.byteLength)
                    chunk.copyTo(data);
                    muxerRef.current.addVideoChunkRaw(data, chunk.type, chunk.timestamp, frameDuration, meta);
                    encodedChunks++;
                },
                error: (e) => { throw e; }
            });
            
            // encoder configuration
            encoderRef.current.configure({
                codec: 'avc1.42001f',
                width: 800,
                height: 600, 
                bitrate: 1_000_000,
                framerate: 30
            }); 

            // TODO: Downloading TAR and processing
            setDetails('Feteching TAR file...');
            const response = await fetch('/api/download-all');
            if (!response.body) throw new Error("Network error");

            const reader = response.body.getReader(); // data getter for stream of data
            const chunks = [];
            let receivedBytes = 0;
            const contentLength = +response.headers.get('Content-Length'); // + unary plus: conversion to integer

            // tar download 
            while (true) {
                const { done, value } = await reader.read();
                if (done) break;
                chunks.push(value);
                receivedBytes += value.length;
                if (contentLength) {
                    setProgress(Math.round((receivedBytes / contentLength) * 50)); // only incremental in the steps of 50, for now
                    setDetails(`Download: ${(receivedBytes / 1024 / 1024).toFixed(1)} MB`);
                }
            }

            // concatenting chunks into a single entity
            const fullBuffer = new Uint8Array(receivedBytes); // memory allocation
            let offset = 0;
            for (const chunk of chunks) {
                fullBuffer.set(chunk, offset); // offset acts as a marker
                offset += chunk.length; 
            }

            //extract
            setStatus('extracting...');
            setDetails('Unpacking TAR...');
            const files = await untar(fullBuffer.buffer)
            const imageFiles = files.filter(f => f.name.toLowerCase().endsWith('.jpg')) // jpg filteration check

            // TODO: Encoding into Videos

            setStatus('encoding');
            let fileCount = 0;

            for (const file of imageFiles){
                fileCount++;
                const currentProgress = 50 + Math.round(fileCount / imageFiles.length);
                setProgress(currentProgress);
                setDetails(`Frame: ${fileCount} / ${imageFiles.length}`);

                const imgBlob = new Blob([file.buffer], { type: 'image/jpeg'});
                const bitmap = await createImageBitmap(imgBlob);

                // TODO: ONNX SUPER RESOLUTION

                // resize if necessary
                const frameBitmap = (ImageBitmap.width != 800 || ImageBitmap.height !== 600) ? 
                await createImageBitmap(bitmap, {resizeWidth: 800, resizeHeight: 600 }) : bitmap;
            
                const frame = new VideoFrame(frameBitmap, { timestamp: (fileCount - 1) * frameDuration})
                encoderRef.current.encode(frame, {keyFrame: fileCount === 1}); // enire image is saved (not just changes) - timelapse anyways

                // memory mangement: conditionally closing 
                frame.close();
                if(frameBitmap !== bitmap) frameBitmap.close();
                bitmap.close();
            }

            // finalizing
            await encoderRef.current.flush();
            muxerRef.current.finalize();

            // create download url
            const { buffer } = muxerRef.current.target;
            const blob = new Blob([buffer], {type: 'video/mp4'});
            setVideoUrl(URL.createObjectURL(blob));
            setStatus('done');

        } catch (err){
            console.error(err);
            setError(err.message);
            setStatus('error');
        }
    
    }

    const reset = () => {
        setStatus('idle'); 
        setVideoUrl(null);
        setProgress(0);
        setDetails(''); 
    }

    return { status, progress, details, videoUrl, error, generateTimelapse, reset}
}