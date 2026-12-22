import { defineConfig } from 'vite'
export default defineConfig({base:'./', server:{watch:{ignored:['**/.cache/**','**/higgsfield/**','**/records/**','**/checks/**','**/buildtools/**','**/.home/**'] }},build:{target:'es2022',chunkSizeWarningLimit:1800}})
