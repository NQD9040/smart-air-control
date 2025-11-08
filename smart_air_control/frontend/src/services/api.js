import axios from "axios";

const API_BASE = "http://localhost:5000/api"; // Flask local hoặc đổi sang ngrok

export const updateControl = async (data) => {
  try {
    const res = await axios.post(`${API_BASE}/control`, data);
    return res.data;
  } catch (err) {
    console.error("❌ API Error:", err);
  }
};
