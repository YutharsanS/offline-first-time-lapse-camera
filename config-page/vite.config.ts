import { defineConfig } from 'vite';
import { viteSingleFile } from 'vite-plugin-singlefile';

export default defineConfig({
  // This tells Vite to use relative paths, preventing 404s on the ESP32
  base: './', 
  
  plugins: [
    // This plugin handles the heavy lifting of inlining CSS and JS into the HTML
    viteSingleFile() 
  ],

  server: {
    proxy: {
      '/api': {
        target: 'http://esp32cam.local', 
        changeOrigin: true,
      }
    }
  },
  
  build: {
    // Targets slightly older browsers for broader compatibility if needed, 
    // though 'esnext' is fine if you only use modern devices to access the config
    target: 'es2015', 
    
    // Disables CSS splitting so it forces it into the single file pipeline
    cssCodeSplit: false, 
    
    // Shrinks the output directory name, standard for Vite
    outDir: '../edge/data',
    
    // Clears the dist folder before every build
    emptyOutDir: true,
    
    rollupOptions: {
      output: {
        // Prevents Vite from creating separate files for dynamic imports
        inlineDynamicImports: true,
      }
    }
  }
});