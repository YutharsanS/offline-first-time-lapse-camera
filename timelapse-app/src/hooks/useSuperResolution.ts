import * as ort from 'onnxruntime-web';
import { useState } from 'react';

// initialize the ONXX session 
const initSession = async (modelPath: string) => {
    return await ort.InferenceSession.create(modelPath, 
        {
          executionProviders: ['webgpu', 'wasm'],
          graphOptimizationLevel: 'all'   // optimization if using web assembly
        }
    )
}

// TODO: write helper function to convert the image to tensor
const imageToTensor = async (imageBitMap: ImageBitmap) => {
    return new ort.Tensor('float32', [], []) // returns empty tensor for now
}

// TODO: write helper function to convert the tensor back to image
const tensorToImage = async (tensor: ort.Tensor) => {
    return new ImageBitmap();
}

const useSuperResolution = () => {
    const [processingTime, setProcessingTime] = useState(0);

    const upscale = async (imageBitMap: ImageBitmap, modelPath: string) => {
        const session = await initSession(modelPath);

        // Pre-process: Bitmap -> Tensor (resize/normalize)
        const tensor = await imageToTensor(imageBitMap);

        // Inference
        const start = performance.now();
        const results = await session.run({
            input: tensor
        })
        const end = performance.now();

        setProcessingTime(end - start); 

        // Post processing: Tensor -> Bitmap
        return tensorToImage(results.output);
    }

    return { upscale, processingTime }
}

export {
    useSuperResolution
}