import time
import serial
import matplotlib.pyplot as plt

def read_value(ser):
    while True:
        try:
            line = ser.readline().decode('ascii')
            # Разбиваем строку по пробелу и конвертируем обе части во float
            v, t = map(float, line.split())
            return v, t
        except ValueError:
            continue

def main():
    # Создаем объект Serial. Убедись, что номер COM-порта совпадает с твоей платой!
    ser = serial.Serial(port='COM3', baudrate=115200, timeout=0.0)
    
    if ser.is_open:
        print(f"Port {ser.name} opened")
    else:
        print(f"Port {ser.name} closed")
        return

    # Списки для хранения результатов измерений
    measure_temperature_C = []
    measure_voltage_V = []
    measure_ts = []
    
    # Зафиксируем время старта измерений
    start_ts = time.time()
    
    # Перед блоком try один раз отправляем команду старта телеметрии
    ser.write("tm_start\n".encode('ascii'))
    print("Telemetry started...")
    
    try:
        while True:
            # Фиксируем текущее время относительно старта
            ts = time.time() - start_ts
            
            # Читаем напряжение и температуру одной строкой из потока телеметрии
            voltage_V, temp_C = read_value(ser)
            
            # Добавляем данные в списки
            measure_ts.append(ts)
            measure_voltage_V.append(voltage_V)
            measure_temperature_C.append(temp_C)
            
            # Выводим отформатированные измерения в терминал
            print(f'{voltage_V:.3f} V - {temp_C:.1f}C - {ts:.2f}s')
            
            # Небольшая задержка, чтобы не перегружать процессор ПК
            time.sleep(0.1)
            
    except KeyboardInterrupt:
        # Перехватываем Ctrl+C для корректного выхода на отрисовку графиков
        print("\nMeasurement stopped by user.")
        
    finally:
        # В finally перед закрытием порта отправляем команду на остановку телеметрии
        ser.write("tm_stop\n".encode('ascii'))
        print("Telemetry stopped.")
        
        # Гарантированно закрываем порт
        ser.close()
        print("Port closed")
        
        if measure_ts:
            plt.subplot(2, 1, 1)
            plt.plot(measure_ts, measure_voltage_V, color='blue')
            plt.title('График зависимости напряжения от времени')
            plt.xlabel('время, с')
            plt.ylabel('напряжение, В')
            plt.grid(True)

            plt.subplot(2, 1, 2)
            plt.plot(measure_ts, measure_temperature_C, color='red')
            plt.title('График зависимости температуры от времени')
            plt.xlabel('время, с')
            plt.ylabel('температура, C')
            plt.grid(True)

            plt.tight_layout()
            plt.show()
        else:
            print("No data collected for plotting.")

if __name__ == "__main__":
    main()