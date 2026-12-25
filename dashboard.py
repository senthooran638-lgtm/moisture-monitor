import sqlite3
import pandas as pd
import streamlit as st

st.title("Dryer Moisture Monitor")

@st.fragment(run_every=5)
def show():
    db = sqlite3.connect("moisture.db")
    df = pd.read_sql("SELECT * FROM log ORDER BY rowid DESC LIMIT 500", db)
    db.close()
    if df.empty:
        st.write("No data received yet")
        return
    df = df.iloc[::-1]
    df["moisture"] = df["data"].str.extract(r"moisture=([\d.]+)").astype(float)

    last = df.iloc[-1]
    if "FAULT" in last["data"]:
        st.error("SENSOR FAULT")
    else:
        st.metric("Moisture (%)", last["moisture"])
    st.caption("Last received at server: " + last["received"])
    st.line_chart(df["moisture"].reset_index(drop=True))
    table = df[["received", "data"]].iloc[::-1]
    table.columns = ["Received Time", "Reading"]
    st.dataframe(table, hide_index=True)

show()
