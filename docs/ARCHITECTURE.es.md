<div align="center">

# MAV · Arquitectura

**Cómo corre una interfaz propia dentro de un firmware que no escribió** · versión 1.0.0

[English](ARCHITECTURE.md) · **Español**

</div>

---

## Contenido

- [Principios de diseño](#principios-de-diseño)
- [El panorama completo](#el-panorama-completo)
- [Cadena de arranque](#cadena-de-arranque)
- [Tomar la pantalla y las teclas](#tomar-la-pantalla-y-las-teclas)
- [Un cuadro, paso a paso](#un-cuadro-paso-a-paso)
- [Apps y pantallas](#apps-y-pantallas)
- [Dibujo](#dibujo)
- [Dos núcleos, un buzón](#dos-núcleos-un-buzón)
- [Guardar tus ajustes](#guardar-tus-ajustes)
- [Mapa de memoria](#mapa-de-memoria)
- [Mapa de la flash](#mapa-de-la-flash)
- [Overlays: más código que RAM](#overlays-más-código-que-ram)
- [Traducciones](#traducciones)
- [Compilación](#compilación)
- [Cómo se construyó MAV](#cómo-se-construyó-mav)
- [Mapa del código](#mapa-del-código)

---

## Principios de diseño

1. **Vivir dentro del firmware, no reemplazarlo.** El firmware de fábrica ya sabe leer FAT, decodificar MP3, hablar
   A2DP y cargar la batería. MAV lo deja funcionando y solo toma lo que ves y lo que tocas.
2. **Nunca tocar lo que no se puede recuperar.** La zona del bootloader nunca se escribe; cada sector parcheado
   conserva el CRC del firmware; cada escritura se respalda antes y se verifica después.
3. **C sin sistema operativo.** Sin libc, sin coma flotante (aritmética de punto fijo en todo, incluso en el juego 3D y
   el afinador), módulos solo en cabeceras compilados como una única unidad.
4. **La RAM es el presupuesto.** Unos 89 KB para lo que siempre debe estar; el resto se carga desde la flash cuando
   hace falta.
5. **Tu firmware sigue siendo tuyo.** Los parches se generan en tu computador con tu propia copia; no se publica código
   del fabricante.

---

## El panorama completo

Piensa en el firmware de fábrica como un motor y en MAV como un tablero nuevo. El motor sigue haciendo lo que ya hace
bien: reproducir MP3, leer la tarjeta SD, hablar Bluetooth, cargar la batería. MAV reemplaza solo las dos tareas que
dibujaban la pantalla y leían las teclas, así que desde ese momento todo lo que ves y tocas es MAV.

```mermaid
flowchart TB
    subgraph L3 [MAV · lo que ves y tocas]
        APPS[apps · mascota · juegos]
        CORE[enrutador de pantallas · dibujo · traducciones · ajustes]
    end
    subgraph L2 [firmware de fábrica · sigue corriendo, ahora invisible]
        LV[lista de tareas de LVGL<br/>2 tareas reemplazadas por MAV]
        SV[FreeRTOS · FatFs · decodificador MP3 · Bluetooth A2DP<br/>micrófono · batería · almacén de ajustes]
    end
    subgraph L1 [hardware]
        HW[SL6801: dos núcleos Cortex-M4 · flash SPI de 2 MB<br/>LCD ST7735S 128 × 160 · 5 teclas en un ADC · radio · micrófono]
    end
    APPS --> CORE
    CORE -->|cuadros, por la rutina de LCD del firmware| LV
    CORE -->|peticiones, por el buzón| SV
    LV --> HW
    SV --> HW
```

<div align="center">

| Capa | Quién la escribió | Dónde vive |
|:--|:--|:--|
| MAV (este repositorio) | el autor de MAV | flash `0x18B000…` (zona de MAV), copiado a la RAM `0x851000` |
| Tres parches pequeños | se generan en tu PC a partir de tu firmware | tres sectores de 4 KB del firmware |
| Firmware de fábrica | el fabricante (no se publica aquí) | flash `0x012000…` |
| ROM de arranque y bootloader | el fabricante del chip | flash `0x000000–0x012000`, **nunca se escribe** |

</div>

---

## Cadena de arranque

```mermaid
sequenceDiagram
    autonumber
    participant ROM as ROM de arranque + bootloader
    participant FW as Firmware de fábrica (tarea gráfica, cpu1)
    participant ST as Stub · flash 0x18B000
    participant LD as Cargador · flash 0x18F000
    participant MAV as MAV · RAM 0x851000
    ROM->>FW: arranca FreeRTOS, LVGL, FatFs, BT
    FW->>FW: inicia la LCD, dibuja la imagen de arranque (parche 0x147000 → pantalla de MAV)
    FW->>ST: crea la página de INICIO (parche 0x11C000 → home_hook)
    ST->>FW: crea la página original (el firmware sigue coherente)
    ST->>LD: autostart
    LD->>LD: copia MP3UI.BIN desde la flash 0x19D000 (o la SD si está dañada), revisa cabecera y CRC32
    LD->>MAV: mav_entry()
    MAV->>FW: reemplaza las tareas de refresco y teclas de LVGL, revisa el CRC de la cola de overlays
    MAV-->>FW: retorna: el firmware sigue funcionando por debajo
```

- **0x147000 (logo de arranque):** 7 bytes hacen que el firmware dibuje una imagen de 128 × 160 de la zona de MAV en vez
  de su reloj de arena, justo después de iniciar la LCD. El cargador reutiliza esa imagen para su barra de carga.
- **0x11C000 (arranque automático):** la llamada que crea la página de inicio va a `home_hook`, que crea la página
  original y luego arranca el cargador. También se redirigen las llamadas que crean las páginas del libro electrónico.
- **0x124000 (filtro del menú):** un clic en el ícono de libros del firmware pasa por `ebook_filter`, que también
  arranca MAV. Fue la primera entrada de MAV y queda como segunda vía.

Cada sector lleva además dos bytes de compensación para que el CRC16 de toda la partición del firmware siga siendo
`0x9142`.

---

## Tomar la pantalla y las teclas

<div align="center">

| | Firmware | MAV |
|:--|:--|:--|
| **Pantalla** | tarea de refresco de LVGL | reemplazada por `ui_hook()`; MAV dibuja con la rutina DMA del propio firmware, sin tocar la configuración de la LCD |
| **Teclas** | tarea de entrada de LVGL | reemplazada por `key_hook()`: MAV lee el ADC de las teclas cada 20 ms y filtra rebotes (mínimo de 4 lecturas, se suelta tras 3 en reposo) |
| **Páginas** | se siguen creando por debajo | nunca se ven: MAV cubre la pantalla, incluida su propia pantalla de USB |

</div>

Las cinco teclas comparten una línea del ADC (una escalera de resistencias), así que solo se puede leer una tecla a la
vez. <kbd>VOL</kbd> se entrega al soltarla; mantenerla produce un evento *hold* a los 700 ms y eventos *repeat* cada
150 ms. Los juegos leen directamente la tecla mantenida.

---

## Un cuadro, paso a paso

Cuando `mav_entry()` termina, el propio planificador de LVGL del firmware sigue llamando a los dos ganchos de MAV en la
cpu1. Nada más de MAV corre por su cuenta: no hay hilos, ni interrupciones, ni `malloc`.

<div align="center">

| Cada | Gancho | Qué hace |
|:--|:--|:--|
| 20 ms | `key_hook()` | una lectura del ADC; una tecla se decide con el mínimo de 4 lecturas (80 ms) y se suelta tras 3 lecturas en reposo; <kbd>VOL</kbd> se vuelve *clic*, *hold* o *repeat*; los eventos van a una cola de 8; mantener <kbd>MENU</kbd> 4 s fuera de un juego reinicia el chip |
| ~33 ms (≈ 30 fps) | `ui_hook()` | espera si la transferencia anterior al LCD sigue en curso (a los 0,3 s rescata el driver del firmware); alimenta el watchdog; lee la batería cada 2 s; entrega las teclas de la cola al enrutador de pantallas; dibuja el cuadro entero; lo envía al LCD |

</div>

```mermaid
sequenceDiagram
    participant ADC as ADC de teclas
    participant K as key_hook · 20 ms
    participant Q as cola de teclas
    participant U as ui_hook · 33 ms
    participant R as enrutador · mav.h
    participant A as app abierta
    participant L as DMA del firmware → LCD
    ADC->>K: una lectura
    K->>Q: MENU · VOL · ⏮ · ⏭ · CENTRO · hold · repeat
    U->>R: ui_input(tecla) por cada tecla en cola
    R->>A: input(tecla)
    U->>R: ui_tick(ahora)
    R->>A: tick(ahora): dibuja en el búfer de pantalla
    U->>L: 128 × 160 × 16 bits, bytes en el orden del LCD
```

Cuando la pantalla se duerme, MAV deja de enviar cuadros y la cpu0 apaga la luz de fondo; la música sigue sonando y la
primera tecla solo despierta la pantalla.

---

## Apps y pantallas

`src/mav.h` es un pequeño enrutador de pantallas: **inicio ↔ carrusel de apps ↔ apps**, con una transición de iris de
280 ms. Música y Bluetooth están siempre en RAM; las demás apps son trozos que se cargan y empiezan con la misma tabla:

```c
typedef struct {
	uint32_t magic;                        /* APP_MAGIC + id de la app, se comprueba tras cargarla */
	void (*enter)(uint32_t now);           /* la app se abre: reinicia su estado */
	int  (*input)(int key, uint32_t now);  /* una tecla; devuelve 1 para salir */
	void (*tick)(uint32_t now);            /* cada cuadro: actualiza y dibuja la pantalla entera */
	int  (*busy)(void);                    /* 1 = MENU es de la app (sin reinicio de 4 s) y la pantalla no se duerme */
} app_api_t;
```

Abrir una app copia su trozo desde la cola de la flash al búfer de dibujo de LVGL (20 KB), lo vuelve a leer para
verificar la copia, comprueba el número mágico y llama a `enter`. Cuando la app devuelve 1, MAV compara los ajustes con
la copia que tomó al abrirla; si algo cambió, se guardan (ver [Guardar tus ajustes](#guardar-tus-ajustes)).

---

## Dibujo

- **Un búfer de pantalla:** `fb[128 × 160]`, RGB565, 40 KB de la RAM de MAV. Cada cuadro se dibuja desde cero: sin
  cuentas de "zonas sucias" y sin restos entre una app y otra.
- **Primitivas** (`src/gfx/gfx.h`): píxeles con transparencia, rectángulos, rectángulos redondeados, líneas, círculos,
  elipses, triángulos y arcos, todo recortado a la pantalla.
- **Texto** (`src/gfx/font.h`): una fuente de 5×8 que decodifica UTF-8 (á é í ó ú ñ ü ç à â ã è ê … ¡ ¿ ♥ ·) a cualquier
  escala entera; cada texto pasa por `tr()` mientras se dibuja, así que cambiar de idioma no necesita reiniciar.
- **Temas** (`src/gfx/theme.h`): los 10 colores de la interfaz cambian los colores de acento (`C_ACCENT`, `C_ACCENT2`).
  Las mascotas usan su propia paleta fija (`K_*`), así que conservan sus colores con cualquier tema.
- **Las mascotas y los escenarios se dibujan con código** a partir de figuras y pequeñas tablas de coordenadas, no se
  guardan como imágenes. Cada pose es una función del tiempo, así que sus animaciones no gastan memoria.
- **Solo enteros:** una tabla de senos de 91 valores, punto fijo 16.16 en el juego 3D y el detector de tono YIN del
  afinador (de Cheveigné y Kawahara, 2002) escrito con enteros.

---

## Dos núcleos, un buzón

El SL6801 tiene dos núcleos Cortex-M4. La tarea gráfica del firmware, y por lo tanto MAV, corre en la **cpu1**. La base
de datos de la SD, FatFs, el reproductor de audio, el Bluetooth, el micrófono, el almacén de ajustes e incluso el
`malloc` del firmware pertenecen a la **cpu0**. Llamarlos desde la cpu1 cuelga el reproductor, así que MAV nunca lo hace.

```mermaid
flowchart LR
    subgraph C1 [cpu1 · tarea gráfica · cada cuadro]
        UI[apps de MAV]
        RD[lee la memoria compartida directamente<br/>estado del reproductor · posición · estado BT]
    end
    subgraph SH [RAM compartida]
        BOX[(buzón 0x868000<br/>pedidos · respuestas · contadores)]
    end
    subgraph C0 [cpu0 · tarea de temporizadores del firmware]
        MSG[mensajero<br/>corre directo desde la flash]
        PRV[pila privada]
        FW[servicios del firmware]
    end
    UI -- escribe el pedido --> BOX
    MSG -- revisa --> BOX
    MSG --> FW
    MSG --- PRV
    FW -- resultado --> MSG
    MSG -- escribe la respuesta --> BOX
    BOX --> UI
    RD -.-> UI
```

- El **mensajero** se engancha a un temporizador periódico del firmware en la cpu0. Corre directo desde la flash y usa
  su propia pila privada, porque la tarea de temporizadores del firmware solo tiene 2 KB.
- Ordena lo que el firmware espera: por ejemplo, detiene el reproductor antes de un nuevo *play*, retiene una conexión
  Bluetooth hasta que termina la búsqueda y abre la captura del micrófono exactamente como lo hace la grabadora del
  firmware.
- Del lado de MAV solo se **lee** la memoria del firmware; todo lo que cambia un estado pasa por el buzón.

<div align="center">

| Por el buzón | Ejemplos | Cómo |
|:--|:--|:--|
| **órdenes** (cola de 8) | reproducir/pausar, siguiente, anterior, reproducir la canción *n*, modo, volumen · Bluetooth encender/apagar, buscar, conectar, desconectar, olvidar · reindexar la biblioteca · luz de fondo | la cpu1 las escribe; el mensajero las ejecuta en orden, con la secuencia que espera el firmware |
| **consultas** (de una en una) | rutas de canciones, la canción actual, filas de artistas y álbumes | la respuesta vuelve como texto en el buzón |
| **ajustes** | leer al encender · guardar al salir de una app | 64 bytes en el almacén de ajustes del firmware |
| **micrófono** | mientras el afinador está abierto | las muestras llegan a un anillo compartido; la captura se cierra sola 300 ms después de que el afinador deja de pedirla |
| **lectura directa** (sin petición) | estado del reproductor, posición de la canción, estado del Bluetooth, batería | la cpu1 solo lee |

</div>

---

## Guardar tus ajustes

- Todo lo que MAV recuerda cabe en **64 bytes** (`cfg_t`, `src/core/config.h`): la mascota, su nombre y el tuyo, color,
  accesorios y escenario, idioma, color de la interfaz, apagado de pantalla, brillo, vista del reproductor y los
  récords de los juegos, más una suma de verificación.
- Al encender, MAV le pide a la cpu0 que los lea del almacén de ajustes del firmware (PSMP, flash `0x1FC000`) mientras
  se ve la imagen de arranque (1,5 s como máximo). Si faltan o están dañados → valores por defecto.
- Los cambios se guardan **al salir de una app**, nunca mientras sigues editando, y la escritura la hace la cpu0 con
  las funciones de ajustes del propio firmware.

---

## Mapa de memoria

<div align="center">

| RAM | Tamaño | Lo usa |
|:--|:--:|:--|
| `0x825A50–0x82AA50` | 20 KB | el búfer de dibujo de LVGL, sin uso mientras corre MAV → **la app o el juego abierto** (overlay) |
| `0x851000–0x867400` | ~89 KB | **MAV residente**: cabecera, código, datos, espacios de la mascota, bss |
| `0x867400–0x867F00` | 2,75 KB | la pila privada del mensajero |
| `0x868000` | — | **buzón** entre la cpu1 y la cpu0 |
| `0x868D00–0x86AA00` | ≤ 7,25 KB | el índice de la biblioteca de música que arma MAV (carpetas, listas ordenadas) |

</div>

---

## Mapa de la flash

La flash SPI NOR es de 2 MB. MAV solo usa espacio que el diseño de fábrica deja vacío, más tres parches de 4 KB.

<div align="center">

| Flash | XIP | Contenido |
|:--|:--|:--|
| `0x000000` | — | ROM de arranque y bootloader · **nunca se escribe** |
| `0x012000` | `0xC12000` | partición del firmware de fábrica (CRC16 `0x9142`) |
| `0x11C000` | `0xD1C000` | ↳ sector parcheado: arranque automático |
| `0x124000` | `0xD24000` | ↳ sector parcheado: filtro del menú |
| `0x147000` | `0xD47000` | ↳ sector parcheado: logo de arranque |
| `0x18B000` | `0xD8B000` | **zona de MAV** + `0x00000` stub, ganchos, lanzador antiguo |
| `0x18F000` | `0xD8F000` | ↳ `+0x04000` cargador |
| `0x193000` | `0xD93000` | ↳ `+0x08000` imagen de arranque (128 × 160 RGB565) |
| `0x19D000` | `0xD9D000` | ↳ `+0x12000` imagen residente de MAV (`MP3UI.BIN`) |
| `0x1B4000` | `0xDB4000` | ↳ `+0x29000` cola de overlays: mascotas, escenarios, apps |
| `0x1D0000` | `0xDD0000` | ↳ `+0x45000` paquete de idiomas |
| `0x1FC000` | `0xDFC000` | almacén de ajustes del firmware (PSMP), donde MAV también guarda los suyos |

</div>

La flash está mapeada en memoria a partir de `0xC00000` (XIP), así que el código de la cola y el mensajero pueden correr
directamente desde ella.

---

## Overlays: más código que RAM

```mermaid
flowchart TB
    T[(cola de overlays en la flash<br/>0x1B4000)] -->|mascota elegida| D[espacio de dibujo<br/>RAM de MAV]
    T -->|fondo elegido| S[espacio de escenario<br/>RAM de MAV]
    T -->|app que se abre| A[zona de apps<br/>búfer de LVGL, 20 KB]
    A --- G1[juegos: snake · stack · laberinto]
    A --- G2[arcade: vuela · rebote]
    A --- G3[toom]
    A --- G4[mi amigo · ajustes · afinador · acerca de · diagnóstico]
```

- El script del enlazador (`device/mav.ld`) pone cada dibujo de mascota, escenario y app en un `OVERLAY` con
  `NOCROSSREFS`: dos trozos que comparten dirección no pueden llamarse entre sí, y el enlazador lo hace cumplir.
- Cada app empieza con una tabla `app_api_t` (`enter`, `input`, `tick`, `busy`) y un número mágico; MAV la revisa
  después de copiarla, y toda la cola se revisa contra un CRC32 guardado en la cabecera de la imagen.
- `tools/check_calls.py` hace fallar la compilación si el código residente llama directo a un overlay.

---

## Traducciones

El español es el idioma fuente: cada texto del código está escrito en español, y `tr()` lo traduce **al dibujarlo**.
`tools/i18n.py` convierte `src/core/strings.tsv` (unos 470 textos × 4 idiomas) en un paquete de hashes FNV-1a más
texto, guardado en la flash. Buscar un texto es una búsqueda binaria sobre los hashes. La herramienta también revisa que
cada traducción quepa en el espacio que le da su pantalla y que cada letra exista en la fuente de MAV.

---

## Compilación

```mermaid
flowchart LR
    SRC[src/**/*.h<br/>device/entry.c] -->|arm-none-eabi-gcc -Os| ELF[mav.elf]
    ELF --> RES[MP3UI.BIN<br/>residente]
    ELF --> TAIL[tail.bin<br/>overlays]
    ELF -->|check_calls.py| OK{{sin llamadas residente → overlay}}
    TSV[strings.tsv] -->|i18n.py| LANG[i18n.bin]
    LDR[loader/*.c *.S<br/>bootimage.bin] --> IMG
    RES --> IMG[mkimage.py]
    TAIL --> IMG
    LANG --> IMG
    IMG --> ZONE[(build/zone.bin)]
    DUMP[(private/flash_dump.bin<br/>tu copia)] -->|mkpatch_ebook.py<br/>mkpatch_autostart.py<br/>mklogo.py| PAT[(private/patches/<br/>3 sectores)]
    ZONE --> FL[flash.sh]
    PAT --> FL
    FL -->|USB, modo bootloader| P([reproductor])
```

<div align="center">

| Objetivo | Hace |
|:--|:--|
| `make device` | compila MAV → `build/MP3UI.BIN` + `build/tail.bin` |
| `make image` | añade el cargador, la imagen de arranque y los idiomas → `build/zone.bin` |
| `make i18n` | revisa las traducciones y rehace el paquete de idiomas |
| `make patches` | los tres sectores del firmware, desde tu copia → `private/patches/` |
| `make check` · `backup` · `flash` · `restore` | hablan con el reproductor (ver la [guía para cargar MAV](FLASHING.es.md)) |

</div>

---

## Cómo se construyó MAV

MAV se construyó desde afuera hacia adentro, sin el código ni la documentación del fabricante, un paso verificado a la
vez.

1. **Primero, la copia.** Toda la flash de 2 MB se leyó por USB en modo bootloader con `smtlink_dump`
   ([smartlink_flash](https://github.com/ilyakurdyukov/smartlink_flash), de Ilya Kurdyukov). Esa copia es la base de
   todo, y la forma de deshacerlo todo.
2. **Leer el firmware.** El firmware (código Thumb-2 para el Cortex-M4) se desensambló con pequeños scripts de Python
   sobre el desensamblador [Capstone](https://www.capstone-engine.org/), siguiendo referencias cruzadas desde textos y
   valores conocidos hasta las piezas que MAV necesita: la lista de tareas de LVGL, las llamadas que crean las
   páginas, la rutina que envía la imagen al LCD, el ADC de las teclas, los gestores del reproductor y del Bluetooth, el
   almacén de ajustes.
3. **Mirarlo en vivo.** En modo lector de tarjetas, `smtlink_dump` puede leer la RAM del reproductor mientras funciona,
   y la RAM sobrevive al conectar el cable. Así un fallo se podía reproducir en el MP3 y luego leer y estudiar todo su
   estado.
4. **Empezar pequeño.** Programas de prueba diminutos, cargados en la RAM por USB, aprendieron a dibujar en la pantalla
   y a volver al firmware sin romperlo. El primer cambio permanente convirtió el ícono de libros del firmware en un
   lanzador de juegos; el gancho de autoarranque llegó después, y con él la pantalla de arranque propia de MAV.
5. **Respetar los dos núcleos.** Los primeros cuelgues mostraron que la base de datos de la SD, el reproductor y el
   Bluetooth son de la cpu0. De ahí nacieron el buzón y el mensajero que corre en la cpu0.
6. **Sin RAM, cargar bajo demanda.** Cuando la parte residente llegó a su límite de ~89 KB, las mascotas, los
   escenarios y las apps pasaron a la cola de la flash como overlays, comprobados con CRC32.
7. **Verificar cada paso.** Los parches se generan con tu propia copia y se rechazan si el firmware no es el soportado;
   cada escritura en la flash se vuelve a leer y se compara; la copia de seguridad lo restaura todo.

---

## Mapa del código

<div align="center">

| Ruta | Qué es |
|:--|:--|
| `src/mav.h` | bucle principal: pantallas, cambio de app, reposo de pantalla, barra de estado |
| `src/apps/menu.h` | el carrusel de apps |
| `src/apps/music.h` | biblioteca, reproductor, visualizador |
| `src/apps/games.h` | menú de juegos, snake, stack, laberinto |
| `src/apps/arcade.h` | vuela y rebote |
| `src/apps/toom.h` | el juego 3D (raycaster, punto fijo 16.16) |
| `src/apps/companion.h` | mi amigo |
| `src/apps/bluetooth.h` | pantalla de Bluetooth |
| `src/apps/tuner.h` | afinador (detección de tono con enteros a 8 kHz) |
| `src/apps/settings.h` | ajustes |
| `src/apps/about.h` | acerca de |
| `src/apps/diag.h` | diagnóstico oculto (mantén <kbd>VOL</kbd> en el carrusel) |
| `src/pets/` | mascotas, escenarios, inicio, globos de diálogo y partículas |
| `src/gfx/` | primitivas, fuente UTF-8, temas |
| `src/core/` | ajustes, overlays, traducciones, versión |
| `src/platform/fw.h` · `fw_mp3.h` | la interfaz con el firmware vista desde la cpu1 |
| `src/platform/cpu0.h` | el mensajero de la cpu0 |
| `device/` | punto de entrada, teclas, script del enlazador |
| `loader/` | stub de arranque, cargador, imagen de arranque |
| `tools/` | constructor de la imagen, generadores de parches, traducciones, grabación |

</div>
