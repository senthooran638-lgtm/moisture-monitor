# Dryer Moisture Monitor

ESP32 reads a moisture signal and sends it over MQTT to a Python server.
Data is stored in SQLite and shown on a Streamlit dashboard.
Readings are saved on the ESP32 when the connection is down.

Run:
pip install paho-mqtt streamlit pandas
python server.py
python -m streamlit run dashboard.py

Status: Wokwi simulation only (potentiometer used as sensor).
