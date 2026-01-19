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

            // TODO: Encoding into Videos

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
        setStaus('idle'); 
        setVideoUrl(null);
        setProgress(0);
        setDetails(''); 
    }

    return { status, progress, details, videoUrl, error, generateTimelapse, reset}
}