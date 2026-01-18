from supabase import create_client, Client
import paho.mqtt.client as mqtt
import datetime

# -------------------------
# Supabase Configuration
# -------------------------
SUPABASE_URL = "https://cjjlizubmunvrmiwstdt.supabase.co"
SUPABASE_KEY = "sb_publishable_zFQ137dlaOhgy2SEQegAcg_r9fY_Ehs"  # service role recommended
supabase: Client = create_client(SUPABASE_URL, SUPABASE_KEY)

# -------------------------
# HiveMQ Cloud Configuration
# -------------------------
MQTT_HOST = "dc46b36c950f4ab8aed8de8aae8b682c.s1.eu.hivemq.cloud"
MQTT_PORT = 8883
MQTT_USER = "Hivemq.test123"
MQTT_PASS = "Hivemq.test123"

TOPIC = "home/+/motion"

# -------------------------
# MQTT Callbacks
# -------------------------
def on_connect(client, userdata, flags, rc):
    print("Connected to HiveMQ with result code", rc)
    client.subscribe(TOPIC)

def on_message(client, userdata, msg):
    topic = msg.topic
    payload = msg.payload.decode()

    # topic format: home/<room>/motion
    room = topic.split("/")[1]
    state = payload

    print(f"Received: room={room}, state={state}")

    # Insert into Supabase
    data = {
        "room": room,
        "state": state
    }

    supabase.table("motion_events").insert(data).execute()
    print("Saved to Supabase")

# -------------------------
# MQTT Client Setup
# -------------------------
client = mqtt.Client()
client.username_pw_set(MQTT_USER, MQTT_PASS)
client.tls_set()  # use system certificates
client.on_connect = on_connect
client.on_message = on_message

client.connect(MQTT_HOST, MQTT_PORT, 60)
client.loop_forever()
