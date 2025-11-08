import { io } from "socket.io-client";

// nếu dùng ngrok -> đổi URL ngrok vào đây
const socket = io("http://localhost:5000", {
  transports: ["websocket"]
});

export default socket;
