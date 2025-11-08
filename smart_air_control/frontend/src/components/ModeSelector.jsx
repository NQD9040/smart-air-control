import React from "react";

export default function ModeSelector({ mode, onChange }) {
  return (
    <div className="flex justify-center gap-6 mt-6">
      <button
        className={`px-5 py-2 rounded-lg font-semibold ${
          mode === "auto" ? "bg-blue-500" : "bg-gray-600"
        }`}
        onClick={() => onChange("auto")}
      >
        🤖 Auto
      </button>
      <button
        className={`px-5 py-2 rounded-lg font-semibold ${
          mode === "manual" ? "bg-green-500" : "bg-gray-600"
        }`}
        onClick={() => onChange("manual")}
      >
        🧍‍♂️ Manual
      </button>
    </div>
  );
}
