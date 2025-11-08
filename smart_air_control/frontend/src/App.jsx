import React, { useEffect, useState } from "react";
import socket from "./services/socket";
import { updateControl } from "./services/api";
import SensorDisplay from "./components/SensorDisplay";
import ACController from "./components/ACController";
import ModeSelector from "./components/ModeSelector";

export default function App() {
  const [temperature, setTemperature] = useState(0);
  const [humidity, setHumidity] = useState(0);
  const [isOn, setIsOn] = useState(false);
  const [targetTemp, setTargetTemp] = useState(25);
  const [mode, setMode] = useState("auto");

  // Socket realtime
  useEffect(() => {
    socket.on("sensor_update", (data) => {
      setTemperature(data.temperature);
      setHumidity(data.humidity);
    });

    socket.on("control_update", (data) => {
      setTargetTemp(data.target_temp);
      setIsOn(data.fan_speed > 0);
    });

    return () => {
      socket.off("sensor_update");
      socket.off("control_update");
    };
  }, []);

  // Auto mode logic
  useEffect(() => {
    if (mode === "auto") {
      let newTemp = 25;
      if (temperature > 30) newTemp = 22;
      else if (temperature < 24) newTemp = 28;
      else newTemp = 25;
      setTargetTemp(newTemp);
      updateControl({ target_temp: newTemp });
    }
  }, [temperature, mode]);

  const handleTempChange = (delta) => {
    if (mode === "manual") {
      setTargetTemp((prev) => {
        const newTemp = Math.min(30, Math.max(16, prev + delta));
        updateControl({ target_temp: newTemp });
        return newTemp;
      });
    }
  };

  const handleToggle = () => {
    const newState = !isOn;
    setIsOn(newState);
    updateControl({ fan_speed: newState ? 1 : 0 });
  };

  return (
    <div className="flex flex-col items-center gap-6 p-6">
      <h1 className="text-3xl font-bold mb-4 text-cyan-400">
        🌬️ Smart Air Controller
      </h1>

      <SensorDisplay temperature={temperature} humidity={humidity} />
      <ModeSelector mode={mode} onChange={setMode} />
      <ACController
        isOn={isOn}
        targetTemp={targetTemp}
        onToggle={handleToggle}
        onTempChange={handleTempChange}
      />
    </div>
  );
}