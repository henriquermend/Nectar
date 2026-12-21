import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

// base './' para funcionar dentro de WebView (JUCE / Tauri) com arquivos locais.
export default defineConfig({
  plugins: [react()],
  base: './',
});
