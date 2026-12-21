# Servidor web que recibe la voz del robot y le devuelve emoción + audio
from fastapi import FastAPI, Request
from fastapi.responses import JSONResponse, Response

from speech import convertir_audio_a_texto
from ia import interpretar_texto
from tts import generar_audio_pcm

import os
from fastapi.responses import FileResponse

app = FastAPI()

# Último audio generado: el robot lo descarga después de recibir la emoción
ultimo_audio = b""


@app.get("/")
def estado():
    return {"estado": "ok", "servicio": "robot-voz"}


@app.post("/robot/voz")
async def robot_voz(request: Request):
    global ultimo_audio
    ultimo_audio = b""  # borrar el audio anterior

    try:
        audio = await request.body()

        if not audio:
            return JSONResponse(
                status_code=400,
                content={"version": 1, "comando": "NINGUNO", "valor": "",
                         "respuesta": "No recibí audio."}
            )

        texto = convertir_audio_a_texto(audio)

        if not texto:
            resultado = {"version": 1, "comando": "EMOCION", "valor": "CONFUNDIDO",
                         "respuesta": "No pude entenderte."}
        else:
            resultado = interpretar_texto(texto)

        # Generar la voz para el parlante del robot
        ultimo_audio = await generar_audio_pcm(resultado.get("respuesta", ""))
        print(f"Audio generado: {len(ultimo_audio)} bytes")

        return resultado

    except Exception as error:
        print("Error:", error)
        return JSONResponse(
            status_code=500,
            content={"version": 1, "comando": "NINGUNO", "valor": "",
                     "respuesta": "Ocurrió un error."}
        )


@app.get("/robot/audio")
def robot_audio():
    # El robot descarga y reproduce este audio
    return Response(content=ultimo_audio, media_type="application/octet-stream")

CARPETA_SONIDOS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "sonidos")


@app.get("/robot/sonidos")
def lista_sonidos():
    # Lista de sonidos disponibles, con su tamaño
    archivos = []
    if os.path.isdir(CARPETA_SONIDOS):
        for nombre in sorted(os.listdir(CARPETA_SONIDOS)):
            if nombre.endswith(".pcm"):
                ruta = os.path.join(CARPETA_SONIDOS, nombre)
                archivos.append({"nombre": nombre, "bytes": os.path.getsize(ruta)})
    return {"archivos": archivos}


@app.get("/robot/sonidos/{nombre}")
def descargar_sonido(nombre: str):
    ruta = os.path.join(CARPETA_SONIDOS, os.path.basename(nombre))
    if not os.path.isfile(ruta):
        return JSONResponse(status_code=404, content={"error": "no existe"})
    return FileResponse(ruta, media_type="application/octet-stream")