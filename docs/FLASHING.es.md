<div align="center">

# MAV · Guía para cargar MAV

**Instalar, actualizar, copia de seguridad y restaurar** · versión 1.0.0

[English](FLASHING.md) · **Español**

<img src="media/flashing.gif" width="92%" alt="Cargar MAV paso a paso"/>

</div>

---

## Contenido

- [Antes de empezar](#antes-de-empezar)
- [Preparación (una sola vez)](#preparación-una-sola-vez)
- [Modo bootloader](#modo-bootloader)
- [Primera instalación](#primera-instalación)
- [Actualizar MAV](#actualizar-mav)
- [Volver al firmware de fábrica](#volver-al-firmware-de-fábrica)
- [Qué se escribe](#qué-se-escribe)
- [Mensajes y qué hacer](#mensajes-y-qué-hacer)
- [Tu carpeta privada](#tu-carpeta-privada)

---

## Antes de empezar

- **Un computador con Linux.** Probado en Ubuntu 22.04. Para el acceso USB se usa `pkexec` (PolicyKit), así que
  necesitas una cuenta que pueda autenticarse como administrador.
- **Un cable USB de datos.** Algunos cables baratos solo cargan.
- **El reproductor correcto.** Smartlink SL6801 con el firmware de fábrica `K177_yp3_1.6.23`. No tienes que revisarlo a
  mano: `make patches` se detiene si algo de tu firmware no es exactamente lo esperado.
- **Cinco minutos tranquilos.** Vas a mantener una tecla presionada durante todo el proceso.

> ⚠️ Escribir la memoria flash siempre tiene algo de riesgo. MAV nunca escribe el bootloader, hace copias antes de
> cada escritura y verifica todo después, pero lo usas bajo tu propia responsabilidad.

---

## Preparación (una sola vez)

MAV habla con el bootloader USB del reproductor por medio de **[smartlink_flash](https://github.com/ilyakurdyukov/smartlink_flash)**
de Ilya Kurdyukov: lo clonas y compilas una vez en `third_party/` (no viene incluido en MAV).

```bash
sudo apt install gcc-arm-none-eabi python3-venv libusb-1.0-0-dev make git

git clone https://github.com/MrDavidAlv/MAV-MP3.git && cd MAV-MP3
git clone https://github.com/ilyakurdyukov/smartlink_flash.git third_party/smartlink_flash
make -C third_party/smartlink_flash                 # compila third_party/smartlink_flash/smtlink_dump
python3 -m venv .venv && .venv/bin/pip install -r tools/requirements.txt

make image                                          # compila build/zone.bin (no hace falta el reproductor)
```

---

## Modo bootloader

El SL6801 tiene un bootloader en su ROM que puede leer y escribir la flash por USB. Para entrar:

1. **Apaga el reproductor** con su switch.
2. **Presiona y mantén la tecla del bootloader.** En el reproductor del autor es **⏭ SIGUIENTE**. Puede cambiar entre
   unidades: si en el paso 4 no aparece `301a:2800`, vuelve a intentarlo con otra tecla.
3. **Conecta el cable USB** al computador sin soltar la tecla. La pantalla se queda apagada.
4. **Compruébalo**, todavía con la tecla presionada:

```console
$ make check
bootloader mode (301a:2800): ready to flash
```

<div align="center">

| `make check` dice | Significa |
|:--|:--|
| `bootloader mode (301a:2800): ready to flash` | ✅ sigue |
| `normal mode (301a:2801): the player is on, as a USB disk` | el reproductor estaba encendido: desconecta, apágalo y empieza otra vez |
| `no SL6801 player connected` | el cable, el puerto, o soltaste la tecla |

</div>

**No sueltes la tecla hasta el final.** Si la sueltas, se sale del modo bootloader.

---

## Primera instalación

Todo esto se hace con el reproductor en modo bootloader y la tecla presionada.

**1. Copia de seguridad de toda la flash** (solo la primera vez):

```console
$ make backup
Reading the whole flash (2 MB). The password prompt is for USB access...
Saved: private/backups/flash_20261213_150102.bin (and private/flash_dump.bin, used to build the patches).
```

**2. Genera los parches del firmware a partir de tu copia.** Esto no toca el reproductor. Las herramientas revisan tu
firmware byte a byte y no siguen si no es el soportado:

```console
$ make patches                                  # (salida resumida)
sector 0x124000: 6 bytes changed, padding 0xD247CE = 4750, FIRM CRC 0x9142
sector_11C000_autostart.bin ready: FIRM CRC 0x9142 (= original), padding 0xD1C29A = cc06
sector_147000_logo.bin ready: 7 bytes changed (...), FIRM CRC 0x9142 (= original)
```

**3. Graba.** Guarda una copia de cada zona que va a escribir, escribe, vuelve a leer todo y lo compara:

```console
$ make flash
Writing MAV (311865 bytes at 0x18B000) and the firmware patches (0x124000, 0x11C000, 0x147000)...
(backup of what was there: private/backups/before_*_20261213_150131.bin; psmp = your saved settings)
VERIFIED: everything was written correctly.
Done. Unplug the USB cable, release the key and switch the player ON.
```

**4. Desconecta el cable, suelta la tecla y enciende con el switch.** Verás la pantalla de arranque de MAV y luego la
mascota en el inicio.

---

## Actualizar MAV

Los parches del firmware no cambian entre versiones de MAV, así que una actualización solo reescribe la zona de MAV:

```bash
git pull
make image
# modo bootloader, tecla presionada
make flash
```

Tus ajustes, tu mascota y los nombres se conservan: viven en el almacén de ajustes del firmware, que `make flash` nunca
escribe (solo lo copia).

---

## Volver al firmware de fábrica

En modo bootloader, con la tecla presionada:

```console
$ make restore
Restoring the three firmware blocks as they came from the factory...
VERIFIED: factory firmware restored (MAV no longer starts).
```

El reproductor vuelve a arrancar con su interfaz original. La zona de MAV se queda en la flash, sin usarse y sin hacer
daño (es espacio que el firmware de fábrica nunca usa). Tu copia completa en `private/backups/` es el último recurso:
guárdala en un lugar seguro.

---

## Qué se escribe

<div align="center">

| Flash | Tamaño | Qué | Cuándo |
|:--|:--:|:--|:--|
| `0x000000–0x012000` | 72 KB | ROM de arranque y bootloader | **nunca** |
| `0x11C000` | 4 KB | parche del firmware: arrancar MAV | `make flash` · `make restore` |
| `0x124000` | 4 KB | parche del firmware: filtro del menú | `make flash` · `make restore` |
| `0x147000` | 4 KB | parche del firmware: logo de arranque | `make flash` · `make restore` |
| `0x18B000–0x1FC000` | hasta 452 KB | zona de MAV (espacio libre en el diseño de fábrica) | `make flash` |
| `0x1FC000` | 16 KB | almacén de ajustes | se lee para la copia, las herramientas nunca lo escriben |

</div>

Cada sector parcheado conserva el CRC propio del firmware (`0x9142`): dos bytes de relleno dentro del sector compensan
el cambio, así que la revisión de integridad del firmware sigue pasando.

---

## Mensajes y qué hacer

<div align="center">

| Mensaje | Qué hacer |
|:--|:--|
| `ERROR: .../smtlink_dump not found` | Compila el programa de grabación: ver [Preparación](#preparación-una-sola-vez). |
| `ERROR: the player must be in BOOTLOADER mode` | Repite el [modo bootloader](#modo-bootloader). |
| `NOTHING WAS READ` / `NOTHING WAS WRITTEN` | Se canceló la contraseña o el reproductor no estaba listo. No cambió nada; inténtalo de nuevo. |
| `ERROR: missing ... Run: make image && make patches` | Ejecútalos y luego `make flash`. |
| `... is not a full 2 MB SL6801 dump (make backup)` | La copia está incompleta: `make backup` otra vez. |
| `the original FIRM CRC does not match` | La copia está dañada o incompleta: `make backup` otra vez. |
| `unexpected instruction ... this firmware is not the supported one` | Tu firmware es otro. **Detente aquí**: MAV no lo soporta. |
| `MISMATCH! Keep the player connected and run install again (or restore).` | Sin soltar la tecla, ejecuta `make flash` otra vez. |
| La pantalla sigue negra después de encender | Entra en modo bootloader y ejecuta `make flash` otra vez, o `make restore`. |

</div>

---

## Tu carpeta privada

Todo lo propio de tu reproductor queda en `private/`, que `.gitignore` deja fuera de git. Nunca la publiques: contiene
código del fabricante y tus propios ajustes.

```
private/
├── flash_dump.bin            tu primera copia completa (la usa make patches)
├── backups/
│   ├── flash_<fecha>.bin     cada copia completa
│   └── before_*_<fecha>.bin  lo que había en cada zona antes de cada make flash
└── patches/
    ├── sector_*_original.bin los tres sectores como venían de fábrica (para make restore)
    └── sector_*_<nombre>.bin los tres sectores parcheados (para make flash)
```
