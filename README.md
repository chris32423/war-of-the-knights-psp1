# War of the Knights para PSP 3004

## Por qué no basta con "convertir" el HTML
El juego original usa **WebGL + Three.js** (sombras, materiales PBR, hierba instanciada, caballos, magos...).
El navegador de la PSP no soporta WebGL ni JavaScript moderno, y la consola tiene 333 MHz y 64 MB de RAM,
así que **ningún HTML 3D de este tipo puede ejecutarse en ella**. La única vía real es un **EBOOT nativo en C**
(homebrew), y eso implica rehacer el juego con gráficos mucho más sencillos.

## Qué incluye esta versión (main.c)
Modo CONQUISTA simplificado, 8 vs 8, en 3D de bajo polígono (480x272, 60 fps):
- Banderas A, B y C: se capturan estando cerca; la bandera sube y cambia de color.
- Puntos: cada bandera que tienes drena a poco a poco los del rival; cada baja resta 1. Gana quien deje al otro a 0.
- Tú eres un caballero azul con espada, escudo (bloqueo) y bola de fuego. Los bots atacan, capturan y reaparecen.
- HUD con barras: puntos azul/rojo, estado de banderas, vida y recarga de fuego.

**No incluye** (por rendimiento/tiempo): caballos, arcos, magos/arqueros enemigos, texto en pantalla, sonido, sombras.

## Controles
| PSP | Acción |
|---|---|
| Stick analógico | Mover |
| L / R (o cruceta ←/→) | Girar la cámara |
| X | Atacar con la espada (apunta solo al enemigo cercano) |
| Cuadrado (mantener) | Bloquear con el escudo (más lento) |
| Círculo | Bola de fuego (recarga 3 s) |
| START | Reiniciar tras ganar/perder |
| HOME | Salir |

Al terminar la partida la pantalla se tiñe: **azul/dorado = victoria, rojo = derrota**.

## Cómo compilarlo
Necesitas el toolchain **PSPSDK / pspdev**. Lo más fácil, con Docker (Windows, Mac o Linux):

    docker run --rm -v "%cd%":/src -w /src pspdev/pspdev make          (Windows cmd)
    docker run --rm -v "$PWD":/src -w /src pspdev/pspdev make          (Mac / Linux)

Esto genera **EBOOT.PBP**. (Alternativa: instalar pspdev directamente: https://pspdev.github.io)

## Cómo instalarlo en la PSP 3004
1. Tu PSP necesita **firmware personalizado (CFW)**, por ejemplo **ARK-4** o 6.61 PRO/LME. Sin CFW no arranca homebrew.
   La 3004 (Slim) es compatible. Con ARK-4 hay que activarlo cada vez que se enciende la consola.
2. Crea en la memory stick la carpeta `PSP/GAME/WarOfTheKnights/` y copia dentro `EBOOT.PBP`.
3. En la PSP: Juego -> Memory Stick -> War of the Knights.

## Aviso importante
Este código **no lo he podido compilar ni probar en una PSP real** (aquí no hay toolchain de PSP);
solo he comprobado que la sintaxis C es correcta. Puede haber que ajustar pequeñas cosas:
- Si al mover el stick izquierda/derecha va al revés, cambia `STRAFE_SIGN` a `-1.0f` en main.c.
- Si ves el mundo "espejado" o el suelo tapa todo, dime qué pasa y lo corrijo.
