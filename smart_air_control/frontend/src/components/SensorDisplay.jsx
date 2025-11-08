import React from "react";
import { motion } from "framer-motion";

export default function SensorDisplay({ temperature, humidity }) {
  const tempColor =
    temperature > 30
      ? "text-red-400"
      : temperature < 22
      ? "text-blue-400"
      : "text-green-400";

  return (
    <div className="bg-slate-800 p-6 rounded-2xl w-full max-w-sm text-center shadow-xl">
      <h2 className="text-xl font-semibold mb-3">🌡️ Nhiệt độ & Độ ẩm</h2>
      <motion.div
        animate={{ scale: [1, 1.05, 1] }}
        transition={{ repeat: Infinity, duration: 2 }}
      >
        <p className={`text-5xl font-bold ${tempColor}`}>{temperature}°C</p>
      </motion.div>
      <p className="text-xl text-cyan-400 mt-2">💧 {humidity}% RH</p>
    </div>
  );
}
