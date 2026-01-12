import { defineConfig } from 'vite';

export default defineConfig({
  server: {
    host: '0.0.0.0', // Allow access from other devices on network
    proxy: {
      '/api': {
        target: 'http://192.168.1.61', // Replace with your ESP32's IP address
        changeOrigin: true,
      }
    }
  }
});
