import { defineConfig } from 'vite';

export default defineConfig({
  server: {
    host: '0.0.0.0', // Allow access from other devices on network
    proxy: {
      '/api': {
        target: 'http://esp32cam.local', // ESP32's mDNS address
        changeOrigin: true,
      }
    }
  }
});
