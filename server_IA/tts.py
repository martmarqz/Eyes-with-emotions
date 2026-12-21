# Convierte el texto de la respuesta en audio para el parlante del robot
import edge_tts   # texto a voz (voces de Microsoft)
import miniaudio  # convierte el MP3 a audio "crudo"

VOZ = "es-CL-CatalinaNeural"
SAMPLE_RATE = 16000   # tiene que coincidir con el ESP32


async def generar_audio_pcm(texto: str) -> bytes:
    """Devuelve el audio en PCM 16 bits, mono, 16 kHz (listo para el ESP32)."""
    if not texto:
        return b""

    comunicador = edge_tts.Communicate(texto, voice=VOZ)
    mp3 = b""
    async for chunk in comunicador.stream():
        if chunk["type"] == "audio":
            mp3 += chunk["data"]

    if not mp3:
        return b""

    decodificado = miniaudio.decode(
        mp3,
        output_format=miniaudio.SampleFormat.SIGNED16,
        nchannels=1,
        sample_rate=SAMPLE_RATE,
    )
    return decodificado.samples.tobytes()