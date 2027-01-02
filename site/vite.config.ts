import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";
import tailwindcss from "@tailwindcss/vite";

export default defineConfig({
  plugins: [react(), tailwindcss()],
  base: "./",
  server: {
    port: 5199,
    host: "127.0.0.1",
  },
  preview: {
    port: 4199,
    host: "127.0.0.1",
  },
});
