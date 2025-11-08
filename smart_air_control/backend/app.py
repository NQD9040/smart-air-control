from flask import Flask, request, jsonify
from flask_cors import CORS
from flask_socketio import SocketIO, emit

app = Flask(__name__)
CORS(app, resources={r"/*": {"origins": "*"}})
socketio = SocketIO(app, cors_allowed_origins="*")

# Lưu dữ liệu cảm biến và trạng thái điều khiển
current_data = {
    "temperature": 0.0,
    "humidity": 0.0,
    "fan_speed": 0,
    "target_temp": 25.0,
}


# ----------- ROUTES -----------

@app.route('/')
def home():
    return "✅ Smart Air Control API is running!"


# 🔹 ESP32 gửi dữ liệu cảm biến
@app.route('/api/sensor', methods=['POST'])
def sensor_data():
    global current_data
    try:
        data = request.get_json()
        if not data:
            print("❌ No JSON data received!")
            return jsonify({"error": "No data"}), 400

        # Cập nhật dữ liệu cảm biến
        current_data["temperature"] = float(data.get("temperature", 0))
        current_data["humidity"] = float(data.get("humidity", 0))

        # Gửi realtime qua SocketIO
        socketio.emit('sensor_update', current_data)
        print(f"📡 Sensor update: {current_data}")

        return jsonify({"message": "Sensor data received", "data": current_data}), 200

    except Exception as e:
        print(f"❌ Error in /api/sensor: {e}")
        return jsonify({"error": str(e)}), 500


# 🔹 Web frontend gửi điều khiển (quạt / nhiệt độ)
@app.route('/api/control', methods=['POST'])
def control_update():
    global current_data
    try:
        data = request.get_json()
        if not data:
            print("❌ No control data received!")
            return jsonify({"error": "No data"}), 400

        if "fan_speed" in data:
            current_data["fan_speed"] = int(data["fan_speed"])
        if "target_temp" in data:
            current_data["target_temp"] = float(data["target_temp"])

        socketio.emit('control_update', current_data)
        print(f"⚙️ Control update: {current_data}")

        return jsonify({"message": "Control updated", "data": current_data}), 200

    except Exception as e:
        print(f"❌ Error in /api/control: {e}")
        return jsonify({"error": str(e)}), 500


# 🔹 Lấy dữ liệu hiện tại
@app.route('/api/status', methods=['GET'])
def get_status():
    return jsonify(current_data), 200


# ----------- SOCKET.IO -----------

@socketio.on('connect')
def handle_connect():
    emit('sensor_update', current_data)
    print("🌐 Client connected via SocketIO")


# ----------- MAIN -----------

if __name__ == '__main__':
    print("🚀 Flask SocketIO server chạy tại http://0.0.0.0:5000")
    socketio.run(app, host='0.0.0.0', port=5000, debug=True)
