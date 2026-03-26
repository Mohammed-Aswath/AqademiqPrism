// Purpose: Reusable accessible slider for dashboard controls.
// Backend integration: Emits normalized values consumed by API service.
export default function ControlSlider({ id, label, min, max, step, value, onChange }) {
  return (
    <label htmlFor={id} className="flex flex-col gap-2 rounded-xl border border-slate-700 bg-slate-900/70 p-4">
      <span className="flex items-center justify-between text-sm font-medium text-slate-200">
        <span>{label}</span>
        <span className="font-mono text-cyan-300">{value.toFixed(step < 1 ? 2 : 0)}</span>
      </span>
      <input
        id={id}
        aria-label={label}
        className="h-2 w-full cursor-pointer appearance-none rounded-full bg-slate-700 accent-cyan-400"
        type="range"
        min={min}
        max={max}
        step={step}
        value={value}
        onChange={(event) => onChange(Number(event.target.value))}
      />
    </label>
  );
}
