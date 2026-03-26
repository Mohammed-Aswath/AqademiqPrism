// Purpose: Tailwind theme setup for calming control dashboard visuals.
// Backend integration: Styling-only config; backend contract handled in service layer.
/** @type {import('tailwindcss').Config} */
export default {
  content: ['./index.html', './src/**/*.{js,jsx}'],
  theme: {
    extend: {
      colors: {
        ocean: {
          700: '#0A3D62',
          800: '#082A44'
        }
      }
    }
  },
  plugins: []
};
