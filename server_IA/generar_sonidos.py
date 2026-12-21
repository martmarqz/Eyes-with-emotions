# Genera los sonidos del robot para la microSD (misma voz del asistente)
import asyncio
import os
import edge_tts
import miniaudio

VOZ = "es-CL-CatalinaNeural"
SAMPLE_RATE = 16000      # igual que el robot
CARPETA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "sonidos")

# nombre del archivo (máx. 8 letras) -> lo que dice
FRASES = {
    "hola":    "¡Hola! Estoy listo para ayudarte.",
    "sinwifi": "No tengo conexión a internet.",
    "sinserv": "No puedo conectarme con mi cerebro en este momento.",
    "dormir":  "Tengo sueño... buenas noches.",
    "despert": "¡Ay! ¡Me despertaste!",
    "miau":    "¡Miau!",
}


async def generar(nombre, texto):
    mp3 = b""
    async for chunk in edge_tts.Communicate(texto, voice=VOZ).stream():
        if chunk["type"] == "audio":
            mp3 += chunk["data"]

    pcm = miniaudio.decode(
        mp3,
        output_format=miniaudio.SampleFormat.SIGNED16,
        nchannels=1,
        sample_rate=SAMPLE_RATE,
    )

    ruta = os.path.join(CARPETA, nombre + ".pcm")
    with open(ruta, "wb") as archivo:
        archivo.write(pcm.samples.tobytes())
    print(f"Creado {ruta}")


async def main():
    os.makedirs(CARPETA, exist_ok=True)
    for nombre, texto in FRASES.items():
        await generar(nombre, texto)


asyncio.run(main())