
import socket

HOST = "192.168.1.20"
PORT = 5000

client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)

try:
    client.connect((HOST, PORT))
    print("STM32 bağlantısı başarılı!\n")

    buffer = ""

    while True:
        data = client.recv(1024)

        if not data:
            print("Bağlantı kapandı.")
            break

        buffer += data.decode("utf-8")

        while "\n" in buffer:
            line, buffer = buffer.split("\n", 1)
            print(line.strip())

except ConnectionError as error:
    print("Bağlantı hatası:", error)

finally:
    client.close()

