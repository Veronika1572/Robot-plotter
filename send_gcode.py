import serial
import time

# ВАЖНО: Укажите ваш COM-порт, к которому подключена ESP32 (например, 'COM3' или 'COM5' в Windows)
PORT = 'COM5' 
BAUD = 115200

def send_gcode(filename):
    try:
        ser = serial.Serial(PORT, BAUD, timeout=2)
        time.sleep(2) # Ждем перезагрузки ESP32 при открытии порта
        print(f"Подключено к {PORT}")

        with open(filename, 'r') as f:
            for line in f:
                line = line.strip()
                if not line or line.startswith(';'):
                    continue
                
                # Отправляем строку
                ser.write((line + '\n').encode('utf-8'))
                print(f"Отправлено: {line}")
                
                # Ждем ответа от ESP32 (опционально, чтобы не переполнить буфер)
                time.sleep(0.05) 
                
                while ser.in_waiting:
                    response = ser.readline().decode('utf-8', errors='ignore').strip()
                    if response:
                        print(f"ESP32: {response}")

        print("G-code успешно отправлен!")
        ser.close()
    except Exception as e:
        print(f"Ошибка: {e}")

if __name__ == "__main__":
    send_gcode("output.gcode")