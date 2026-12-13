<div align="center">

<img src="docs/media/cover.gif" width="88%" alt="MAV funcionando en el reproductor MP3"/>

# MAV

### Música · Amigo · Videojuegos

**Un sistema operativo propio para un reproductor MP3 chino barato.**<br>
Música, una mascota virtual y seis juegos, en una pantalla de 128 × 160 y cinco teclas.

[![Versión](https://img.shields.io/badge/versi%C3%B3n-1.0.0-2f8cff)](CHANGELOG.md)
[![Chip](https://img.shields.io/badge/chip-Smartlink%20SL6801-555)](#el-reproductor)
[![CPU](https://img.shields.io/badge/CPU-ARM%20Cortex--M4-0091BD?logo=arm&logoColor=white)](#cómo-funciona)
[![Lenguaje](https://img.shields.io/badge/C-freestanding%2C%20sin%20libc-A8B9CC?logo=c&logoColor=white)](src)
[![Pantalla](https://img.shields.io/badge/pantalla-128%C3%97160%20ST7735S-ff9f43)](#el-reproductor)
[![Idiomas](https://img.shields.io/badge/idiomas-ES%20%C2%B7%20EN%20%C2%B7%20PT%20%C2%B7%20FR-3ddc84)](src/core/strings.tsv)
[![Licencia](https://img.shields.io/badge/Licencia-Apache%202.0-green.svg)](LICENSE)
![Visitas](https://komarev.com/ghpvc/?username=MrDavidAlv&repo=MAV-MP3&label=Visitas&color=brightgreen)

[English](README.md) · **Español**

</div>

---

## Contenido

- [¿Qué es MAV?](#qué-es-mav)
- [Funciones](#funciones)
- [Cómo se juega cada juego](#cómo-se-juega-cada-juego)
- [MAV en la vida real](#mav-en-la-vida-real)
- [El reproductor](#el-reproductor)
- [Inicio rápido](#inicio-rápido)
- [Cargar MAV paso a paso](#cargar-mav-paso-a-paso)
- [Cómo funciona](#cómo-funciona)
- [Estructura del proyecto](#estructura-del-proyecto)
- [Documentación](#documentación)
- [Seguridad y recuperación](#seguridad-y-recuperación)
- [Limitaciones conocidas](#limitaciones-conocidas)
- [Sobre mí](#sobre-mí)
- [Créditos](#créditos)
- [Licencia](#licencia)

---

## ¿Qué es MAV?

MAV es una interfaz completa, escrita desde cero en C, para un reproductor MP3 sin marca que cuesta unos pocos dólares
por internet. Reemplaza todo lo que ves en la pantalla, mientras el firmware de fábrica sigue funcionando por debajo
como un motor invisible: lee la tarjeta SD, decodifica el audio y maneja el Bluetooth. Todo lo demás lo hace MAV.

<div align="center">

| | |
|:--|:--|
| 🎵 **Música** | Tu biblioteca de la SD por canción, carpeta, artista y álbum, con visualizador en vivo, aleatorio y repetición. |
| 🐾 **Amigo** | Una mascota virtual en la pantalla de inicio. Come, duerme y juega, y la puedes vestir. Hay once para escoger. |
| 🎮 **Videojuegos** | Seis juegos originales pensados para cinco teclas, incluido un pequeño juego de disparos en 3D. |
| 🎸 **Y más** | Un afinador que escucha por el micrófono del reproductor, audio Bluetooth, 4 idiomas y 10 colores. |

</div>

> No se borra nada del reproductor: MAV vive en un espacio de la memoria flash que el firmware de fábrica nunca usó, y
> los parches del firmware se deshacen con un solo comando.

---

## Funciones

<div align="center">

**Las cinco teclas:** <kbd>MENU</kbd> arriba · <kbd>VOL</kbd> abajo · <kbd>⏮</kbd> izquierda · <kbd>⏭</kbd> derecha · <kbd>CENTRO</kbd> en medio<br>
<sub>Casi en todas partes, <kbd>MENU</kbd> es volver. Los GIF muestran MAV en inglés; el idioma se cambia en ajustes.</sub>

</div>

<table>
<tr>
<td align="center" valign="top" width="33%">
<img src="docs/media/boot.gif" width="230" alt="Encender"/><br>
<b>⚡ Encender</b><br>
<sub>La pantalla de arranque y luego tu mascota te saluda.</sub><br><br>
switch en ON: arranca desde la flash<br>
mantener <kbd>MENU</kbd> 4 s: reiniciar
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/home.gif" width="230" alt="Inicio"/><br>
<b>🏠 Inicio</b><br>
<sub>Tu mascota camina, habla, come y duerme.</sub><br><br>
<kbd>MENU</kbd> acariciar · <kbd>VOL</kbd> comida<br>
<kbd>⏮</kbd> jugar · <kbd>⏭</kbd> especial<br>
<kbd>CENTRO</kbd> abrir las apps
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/pets.gif" width="230" alt="Once mascotas"/><br>
<b>🐾 11 mascotas</b><br>
<sub>Cada una con su mundo, su comida y su movimiento especial.</sub><br><br>
elige la tuya en <i>mi amigo</i><br>
te saluda en el inicio
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<img src="docs/media/menu.gif" width="230" alt="Apps"/><br>
<b>📱 Apps</b><br>
<sub>Tus apps en un carrusel animado.</sub><br><br>
<kbd>⏮</kbd> <kbd>⏭</kbd> pasar<br>
<kbd>CENTRO</kbd> abrir<br>
<kbd>MENU</kbd> volver al inicio
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/music.gif" width="230" alt="Música"/><br>
<b>🎵 Música</b><br>
<sub>Canciones, carpetas, artistas, álbumes, visualizador.</sub><br><br>
<kbd>CENTRO</kbd> reproducir / pausar<br>
<kbd>⏮</kbd> <kbd>⏭</kbd> anterior / siguiente<br>
<kbd>VOL</kbd> un clic: volumen<br>
mantener <kbd>VOL</kbd> 2 s: aleatorio
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/games.gif" width="230" alt="Juegos"/><br>
<b>🎮 Juegos</b><br>
<sub>snake · stack · laberinto · toom · vuela · rebote</sub><br><br>
<kbd>⏮</kbd> <kbd>⏭</kbd> elegir · <kbd>CENTRO</kbd> jugar<br>
<a href="#cómo-se-juega-cada-juego">controles de cada juego ↓</a>
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<img src="docs/media/companion.gif" width="230" alt="Mi amigo"/><br>
<b>🎨 Mi amigo</b><br>
<sub>Nombre, color, gafas, bufanda, sombrero y mundo.</sub><br><br>
<kbd>MENU</kbd> <kbd>VOL</kbd> fila<br>
<kbd>⏮</kbd> <kbd>⏭</kbd> cambiar<br>
<kbd>CENTRO</kbd> escribir · guardar
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/keyboard.gif" width="230" alt="Teclado"/><br>
<b>⌨️ Teclado</b><br>
<sub>Escribe nombres: abc · ABC · 123, tildes y ♥.</sub><br><br>
<kbd>⏮</kbd> <kbd>⏭</kbd> <kbd>MENU</kbd> <kbd>VOL</kbd> moverse<br>
<kbd>CENTRO</kbd> pulsar la tecla<br>
⌫ borrar · ◀ ▶ cursor · OK guardar
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/bluetooth.gif" width="230" alt="Bluetooth"/><br>
<b>🎧 Bluetooth</b><br>
<sub>Busca, conecta y reconecta solo tus audífonos.</sub><br><br>
<kbd>MENU</kbd> <kbd>VOL</kbd> moverse<br>
<kbd>CENTRO</kbd> encender · buscar · conectar<br>
mantener <kbd>VOL</kbd> olvidar
</td>
</tr>
<tr>
<td align="center" valign="top" width="33%">
<img src="docs/media/tuner.gif" width="230" alt="Afinador"/><br>
<b>🎸 Afinador</b><br>
<sub>Escucha por el micrófono integrado.</sub><br><br>
<kbd>⏮</kbd> <kbd>⏭</kbd> guitarra · cromático · uke · bajo<br>
<kbd>VOL</kbd> Do Re Mi ↔ C D E<br>
<kbd>CENTRO</kbd> fijar la cuerda
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/settings.gif" width="230" alt="Ajustes"/><br>
<b>⚙️ Ajustes</b><br>
<sub>4 idiomas, 10 colores, reposo, brillo.</sub><br><br>
<kbd>MENU</kbd> <kbd>VOL</kbd> fila<br>
<kbd>⏮</kbd> <kbd>⏭</kbd> cambiar<br>
<kbd>CENTRO</kbd> en <i>listo</i>: guardar
</td>
<td align="center" valign="top" width="33%">
<img src="docs/media/usb.gif" width="230" alt="USB"/><br>
<b>🔌 USB</b><br>
<sub>Conéctalo al computador: la SD aparece como unidad.</sub><br><br>
copia tu música y desconecta<br>
la biblioteca se actualiza sola
</td>
</tr>
</table>

<div align="center">
<sub>Cada pantalla y cada tecla en detalle: <a href="docs/USER_GUIDE.es.md">guía de uso</a>.</sub>
</div>

---

## Cómo se juega cada juego

<div align="center">

| Juego | <kbd>⏮</kbd> | <kbd>⏭</kbd> | <kbd>MENU</kbd> | <kbd>VOL</kbd> | <kbd>CENTRO</kbd> | Objetivo |
|:--|:--:|:--:|:--:|:--:|:--:|:--|
| 🐍 **snake** | girar a la izq. | girar a la der. | pausa | — | pausa | Come manzanas y crece. No hay bordes: sales por el otro lado. 5 velocidades; muros desde el nivel 2. |
| 🧱 **stack** | mover a la izq. | mover a la der. | pausa | bajar rápido | girar | Completa filas. Si la pila llega arriba: *stack overflow*. |
| 🌀 **laberinto** | izquierda | derecha | arriba | abajo | salir | Llega a la moneda antes de que te atrape la bola roja. El nivel 5 es modo SLAM: solo ves lo que alcanza tu lidar. |
| 👾 **toom** | girar a la izq. | girar a la der. | avanzar | láser | pausa | Caza todos los bugs en 3 niveles y llega al portal. Recoge baterías (+35 ♥) y munición de láser. |
| 🛸 **vuela** | aletear | aletear | pausa | aletear | aletear | Pasa por los huecos entre las torres. Un ♥ en el hueco vale 3 puntos. |
| 🏓 **rebote** | barra a la izq. | barra a la der. | pausa | — | lanzar | Rompe los 5 muros. Los bugs aguantan dos golpes. |

</div>

---

## MAV en la vida real

<div align="center">

<img src="docs/media/photos/bus-day.jpg" width="31%" alt="MAV en el bus, de día"/>
<img src="docs/media/photos/bus-night.jpg" width="31%" alt="MAV en el bus, de noche"/>
<img src="docs/media/photos/bus-night-2.jpg" width="31%" alt="Visualizador de música de noche"/>

<img src="docs/media/photos/desk-companion.jpg" width="31%" alt="App mi amigo"/>
<img src="docs/media/photos/desk-music.jpg" width="31%" alt="Reproduciendo"/>
<img src="docs/media/photos/desk-games.jpg" width="31%" alt="App de juegos"/>

<sub>Mi reproductor de todos los días en el transporte público. Las fotos son del desarrollo, así que algunas pantallas
muestran versiones anteriores de la interfaz.</sub>

</div>

---

## El reproductor

<div align="center">

| | |
|:--|:--|
| **Se vende como** | "Reproductor MP3/MP4 portátil con pantalla" (genérico, tiendas en línea) |
| **SoC** | Smartlink **SL6801** (marcado "Jointbees MP3"), ARM Cortex-M4 de dos núcleos |
| **Flash** | 2 MB SPI NOR (la música va en la microSD) |
| **Pantalla** | 1,8" ST7735S, 128 × 160, RGB565 |
| **Teclas** | 5: una rueda con MENU, VOL, ⏮, ⏭ y un botón central |
| **Audio** | jack de 3,5 mm, Bluetooth A2DP, micrófono integrado |
| **Tamaño** | 92 × 43 × 9 mm |
| **Firmware de fábrica** | `K177_yp3_1.6.23` (el único que MAV soporta) |

</div>

> **¿Mi reproductor es igual?** Conéctalo encendido. Si `lsusb` muestra `301a:2801`, tiene un chip de la misma familia.
> Después, las herramientas de MAV comprueban byte a byte que tu firmware sea el soportado antes de construir nada.

---

## Inicio rápido

```bash
# 1. Herramientas (Ubuntu / Debian)
sudo apt install gcc-arm-none-eabi python3-venv libusb-1.0-0-dev make git

# 2. MAV y el programa para grabar por USB
git clone https://github.com/MrDavidAlv/MAV-MP3.git && cd MAV-MP3
git clone https://github.com/ilyakurdyukov/smartlink_flash.git third_party/smartlink_flash
make -C third_party/smartlink_flash
python3 -m venv .venv && .venv/bin/pip install -r tools/requirements.txt

# 3. Compilar
make image            # → build/zone.bin

# 4. Con el reproductor en modo bootloader (siguiente sección)
make check            # "bootloader mode (301a:2800): ready to flash"
make backup           # toda tu flash de 2 MB → private/backups/   (la primera vez)
make patches          # los 3 parches del firmware, hechos con TU copia
make flash            # graba, vuelve a leer y verifica
```

---

## Cargar MAV paso a paso

<div align="center">
<img src="docs/media/flashing.gif" width="92%" alt="Cargar MAV: apagar, mantener SIGUIENTE, conectar el USB, ejecutar make, desconectar, encender"/>
</div>

<br>

<div align="center">

| # | Paso | Detalle |
|:--:|:--|:--|
| 1 | **Apaga con el switch** | Pon el interruptor en OFF. |
| 2 | **Mantén ⏭** | Presiona y no sueltes la tecla del bootloader. En mi reproductor es **⏭ SIGUIENTE**; en otros puede ser otra tecla. |
| 3 | **Conecta el USB** | Sin soltar la tecla, conecta el reproductor al computador. `make check` debe decir `301a:2800`. |
| 4 | **Ejecuta los comandos** | Sigue sin soltar. Ejecuta `make backup` (solo la primera vez), `make patches` y `make flash`. Te pide tu contraseña una vez, para el acceso USB (`pkexec`). |
| 5 | **Espera el VERIFIED** | El script vuelve a leer todo y escribe `VERIFIED: everything was written correctly.` |
| 6 | **Desconecta, suelta, enciende** | Desconecta el cable, suelta la tecla y enciende con el switch. Arranca MAV. |

</div>

La guía completa, con actualizaciones, restauración y solución de problemas, está en
**[docs/FLASHING.es.md](docs/FLASHING.es.md)**.

---

## Cómo funciona

MAV no reemplaza el firmware de fábrica: funciona **dentro** de él. Tres parches pequeñitos (un sector de 4 KB cada
uno, sin cambiar el CRC del firmware) hacen que, al encender, el firmware le entregue la pantalla y las teclas a MAV.

```mermaid
flowchart LR
    A([Encender]) --> B[ROM de arranque<br/>nunca se toca]
    B --> C[Firmware de fábrica<br/>FreeRTOS · LVGL · FatFs · BT]
    C -->|gancho parcheado<br/>sector 0x11C000| D[Cargador de MAV<br/>flash 0x18F000]
    D -->|revisa el CRC32,<br/>copia a la RAM| E[MAV<br/>RAM 0x851000]
    E -->|dibuja cada cuadro,<br/>lee las teclas| F([Pantalla y teclas])
```

El SL6801 tiene dos núcleos. MAV corre en la **cpu1**, dentro de la tarea gráfica del firmware. Todo lo que toca la
tarjeta SD, el reproductor de audio, el Bluetooth, el micrófono o los ajustes guardados pertenece a la **cpu0**, así que
MAV nunca llama esas funciones directamente: deja un pedido en un buzón y un pequeño mensajero en la cpu0 lo ejecuta.

```mermaid
flowchart LR
    subgraph C1 [cpu1 · tarea gráfica]
        UI[MAV<br/>apps · mascota · juegos]
    end
    subgraph SH [RAM compartida]
        BOX[(buzón<br/>0x868000)]
    end
    subgraph C0 [cpu0 · tareas del firmware]
        MSG[mensajero de MAV<br/>corre desde la flash]
        FW[servicios del firmware<br/>biblioteca SD · reproductor · BT · micrófono · ajustes]
    end
    UI -- pedido --> BOX
    BOX -- pedido --> MSG
    MSG --> FW
    FW -- resultado --> MSG
    MSG -- respuesta --> BOX
    BOX -- respuesta --> UI
```

La RAM es lo más escaso (la parte residente de MAV tiene unos 89 KB). Lo que no se necesita siempre se queda en la flash
y se copia cuando hace falta: solo la mascota elegida y su escenario, y solo la app o el juego que está abierto.

<div align="center">

| Flash | Contenido |
|:--|:--|
| `0x000000` | ROM de arranque y bootloader (**nunca se escribe**) |
| `0x012000` | firmware de fábrica, con 3 sectores parcheados: `0x11C000` arranque · `0x124000` filtro del menú · `0x147000` logo |
| `0x18B000` | **zona de MAV**: stub · cargador · imagen de arranque · MAV · overlays (mascotas, escenarios, apps) · idiomas |
| `0x1FC000` | el almacén de ajustes del firmware (MAV también guarda ahí los tuyos) |

</div>

Todo lo demás (el panorama completo, la cadena de arranque, qué pasa en cada cuadro, cómo se cargan las apps, cómo
funcionan el dibujo, el buzón y tus ajustes, los mapas de memoria y de flash, la compilación y **cómo se construyó
MAV**) está explicado en **[docs/ARCHITECTURE.es.md](docs/ARCHITECTURE.es.md)**.

---

## Estructura del proyecto

```
MAV-MP3/
├── src/                  MAV (C solo en cabeceras, sin libc, sin coma flotante)
│   ├── mav.h             bucle principal, pantallas, cambio de app
│   ├── apps/             música · juegos · arcade · toom · mi amigo · bluetooth · afinador · ajustes · menú
│   ├── pets/             las 11 mascotas, sus escenarios y la pantalla de inicio
│   ├── gfx/              dibujo, fuente UTF-8, temas de color
│   ├── core/             ajustes, overlays, traducciones (strings.tsv), versión
│   └── platform/         interfaz con el firmware (cpu1) y el mensajero de la cpu0
├── device/               punto de entrada, script del enlazador y teclas del reproductor
├── loader/               cargador en flash, stub de arranque e imagen de arranque
├── tools/                herramientas para compilar, parchear y grabar
├── docs/                 guías, manuales, GIF y fotos
└── Makefile
```

---

## Documentación

<div align="center">

| Guía | Qué tiene |
|:--|:--|
| **[Guía de uso](docs/USER_GUIDE.es.md)** | cada pantalla y cada tecla |
| **[Guía para cargar MAV](docs/FLASHING.es.md)** | instalar, actualizar, copia de seguridad, restaurar, problemas |
| **[Arquitectura](docs/ARCHITECTURE.es.md)** | cómo funciona y cómo se construyó: arranque, cada cuadro, apps, dibujo, dos núcleos, memoria y flash, compilación |
| **[Manual (PDF)](docs/manual/MAV-manual-es.pdf)** | el manual de uso, listo para imprimir |
| **[Cambios](CHANGELOG.md)** | versiones |
| **[Avisos de terceros](THIRD_PARTY_NOTICES.md)** | qué usa MAV de otros proyectos, y sus licencias |

</div>

---

## Seguridad y recuperación

- **El bootloader nunca se escribe.** La zona de la ROM de arranque (`0x000000–0x012000`) queda fuera de toda escritura
  de MAV, así que el modo bootloader siempre está ahí para recuperar el reproductor.
- **Primero la copia.** `make backup` guarda toda tu flash, y `make flash` guarda cada zona antes de escribirla.
- **Escritura verificada.** Después de grabar, se vuelve a leer todo y se compara byte a byte.
- **Tu firmware sigue siendo tuyo.** Los parches se generan con *tu* copia y se quedan en `private/`, que nunca se sube
  al repositorio. Aquí no se publica código del fabricante.
- **Deshacer.** `make restore` deja los tres sectores del firmware exactamente como venían de fábrica.

> ⚠️ Este proyecto escribe en la memoria flash del aparato. Se ha probado muchas veces en el reproductor real, con una
> versión de firmware, pero lo usas bajo tu propia responsabilidad.

---

## Limitaciones conocidas

- Solo se soporta el firmware `K177_yp3_1.6.23`; las herramientas rechazan cualquier otro.
- El Bluetooth está probado con audífonos. Algunos parlantes aparecen en la búsqueda pero todavía no conectan.
- La tecla del bootloader cambia entre unidades. En el mío es ⏭ SIGUIENTE; si en el tuyo no funciona, prueba las demás.
- Los visores de video, fotos y libros del firmware de fábrica no hacen parte de MAV.

---

## Sobre mí

<div align="center">

<img src="https://github.com/MrDavidAlv.png" width="110" alt="mrdavidalv"/>

### Mario David Alvarez Vallejo · `mrdavidalv`

MAV empezó con un MP3 barato y una idea: hacerlo de verdad mío.<br>
La idea es mía; la hice realidad con ayuda de la IA.

[![GitHub](https://img.shields.io/badge/GitHub-mrdavidalv-181717?logo=github)](https://github.com/MrDavidAlv)
[![Instagram](https://img.shields.io/badge/Instagram-mrdavidalv-E4405F?logo=instagram&logoColor=white)](https://instagram.com/mrdavidalv)
[![Facebook](https://img.shields.io/badge/Facebook-mrdavidalv-1877F2?logo=facebook&logoColor=white)](https://facebook.com/mrdavidalv)
[![X](https://img.shields.io/badge/X-mrdavidalv-000000?logo=x)](https://x.com/mrdavidalv)

**Si MAV te sacó una sonrisa, regálale una ⭐ y compártelo con alguien que tenga un MP3 olvidado en un cajón.**

</div>

---

## Créditos

MAV no existiría sin estos dos proyectos. Qué usa MAV exactamente de cada uno, y sus licencias, está en
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

<div align="center">

| Proyecto | Autor | Qué usa MAV |
|:--|:--|:--|
| **[smartlink_flash](https://github.com/ilyakurdyukov/smartlink_flash)** | Ilya Kurdyukov | `smtlink_dump`, la herramienta detrás de cada operación por USB (copia de seguridad, grabar, verificar, restaurar) y de las lecturas de la memoria del reproductor que hicieron posible la ingeniería inversa; sus notas sobre el modo bootloader y las sumas de verificación del firmware. Se descarga y compila aparte, no está incluido aquí. |
| **[Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)** | Adafruit Industries | la fuente clásica de 5×7 de la que parte la fuente de texto de MAV (licencia BSD). |

</div>

Gracias. ♥

---

## Licencia

**Autor**: Mario David Alvarez Vallejo<br>
**Repositorio**: [github.com/MrDavidAlv/MAV-MP3](https://github.com/MrDavidAlv/MAV-MP3)<br>
**Versión**: 1.0.0<br>
**Licencia**: Apache 2.0, ver [LICENSE](LICENSE)

Las partes de terceros conservan sus propias licencias: ver [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). MAV es un
proyecto independiente, sin relación con el fabricante del reproductor ni con el del chip.
