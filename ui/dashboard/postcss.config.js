// Purpose: PostCSS pipeline for Tailwind utility compilation.
// Backend integration: UI remains backend-agnostic and calls bridge services only.
export default {
  plugins: {
    tailwindcss: {},
    autoprefixer: {}
  }
};
