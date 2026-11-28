import pandas as pd
import numpy as np
import tensorflow as tf
from tensorflow.keras.models import Sequential
from tensorflow.keras.layers import Dense

# --- Codigo auto-generado por Nexo Transpiler ---

def crear_modelo_compilado():
    m = Sequential([Dense(64, activation='relu'), Dense(32, activation='relu'), Dense(1)])
    m.compile(optimizer='adam', loss='mse')
    return m

datos = pd.read_csv("animales.csv")
# Limpieza del dataset
datos = datos.dropna().reset_index(drop=True)
# Division de datos
train_len = int(len(datos) * 0.800000)
train_data = datos.iloc[:train_len]
val_data = datos.iloc[train_len:]
modelo = crear_modelo_compilado()
for i in range(5):
    # Entrenando ANN (Keras Model)
    # Asumiendo ultima columna como target e ignorando no numericas para el demo
    X_train = train_data.select_dtypes(include=['number']).iloc[:, :-1]
    y_train = train_data.select_dtypes(include=['number']).iloc[:, -1]
    modelo.fit(X_train, y_train, epochs=1, verbose=0)
resultado = float(modelo.predict(val_data.select_dtypes(include=['number']).iloc[:, :-1]).mean())
if resultado > 0.8 :
    print("Prediccion confiable")
    modelo.save("modelo_final.nexo")
else:
    print("Ajuste requerido")
