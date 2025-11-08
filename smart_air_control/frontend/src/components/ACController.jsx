import React from "react";
import { motion } from "framer-motion";

export default function ACController({ isOn, targetTemp, onToggle, onTempChange }) {
  return (
    <div className="bg-slate-800 p-6 rounded-2xl shadow-xl w-full max-w-sm text-center mt-6">
      <h2 className="text-xl font-semibold mb-4">❄️ Điều hòa</h2>
      <motion.div
        className={`rounded-lg py-6 px-4 ${
          isOn ? "bg-blue-600" : "bg-gray-600"
        }`}
        animate={{ opacity: isOn ? 1 : 0.6 }}
      >
        <p className="text-5xl font-bold">{targetTemp}°C</p>
        <p className="text-sm mt-2">{isOn ? "Đang bật" : "Đang tắt"}</p>
      </motion.div>

      <div className="flex justify-center mt-4 gap-4">
        <button
          className="bg-gray-700 hover:bg-gray-600 px-4 py-2 rounded-lg"
          onClick={() => onTempChange(-1)}
        >
          ➖
        </button>
        <button
          className="bg-gray-700 hover:bg-gray-600 px-4 py-2 rounded-lg"
          onClick={() => onTempChange(1)}
        >
          ➕
        </button>
      </div>

      <button
        className={`mt-6 px-5 py-2 rounded-xl font-semibold ${
          isOn ? "bg-red-500 hover:bg-red-600" : "bg-green-500 hover:bg-green-600"
        }`}
        onClick={onToggle}
      >
        {isOn ? "Tắt điều hòa" : "Bật điều hòa"}
      </button>
    </div>
  );
}
