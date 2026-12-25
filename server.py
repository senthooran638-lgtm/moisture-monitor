import sqlite3, time
import paho.mqtt.client as mqtt

db = sqlite3.connect("moisture.db", check_same_thread=False)
db.execute("CREATE TABLE IF NOT EXISTS log (received TEXT, data TEXT)")

def on_connect(client, userdata, flags, reason_code, properties):
    client.subscribe("moisture_ngl_7391/data")
    print("Server connected")

def on_message(client, userdata, msg):
    text = msg.payload.decode(errors="replace")
    db.execute("INSERT INTO log VALUES (?, ?)",
               (time.strftime("%Y-%m-%d %H:%M:%S"), text))
    db.commit()
    print("SAVED:", text)

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
client.on_connect = on_connect
client.on_message = on_message
client.connect("broker.hivemq.com", 1883)
client.loop_forever()