# Prince of Persia: The Lost Crown VR (fork con mandos VR)

*[English](README.md) · Español*

> **Esto es un fork de [scubasteve2365/LostCrownVR](https://github.com/scubasteve2365/LostCrownVR).** Todo el trabajo de VR es del autor original. Este fork añade:
> - **Soporte de mandos VR**: juega con los mandos de tu visor (Meta Touch, Index, WMR, Vive) en lugar de con un mando, con los botones configurables y los avisos del juego mostrando tus botones VR. Ver [Mandos VR](#mandos-vr).
> - **Menú VR en castellano o inglés**, a elegir en el propio menú, y una pestaña CONTROLES VR para cambiar los botones.
> - El menú VR se abre con un clic del stick izquierdo.
>
> Las descargas están en la página de [Releases](../../releases) de este fork. Los problemas con los mandos VR, por favor, coméntalos aquí y no en el proyecto original.

VR estereoscópica real para Prince of Persia: The Lost Crown. Los dos ojos se dibujan en el mismo instante del juego, así que no hay parpadeo entre ojos ni deformaciones. El juego se convierte en una maqueta flotando delante de ti: su mundo 3D sigue siendo 3D, de modo que los fondos quedan detrás del escenario y el Príncipe y el primer plano salen hacia ti. Se juega sentado, con un mando o con los mandos VR usados como uno; no hay controles de movimiento.

![Los dos ojos](docs/both-eyes.jpg)

**Descarga:** ver [Releases](../../releases).

**Apoyo al autor original:** el mod es gratis. Si te gusta, puedes [invitarle a un café](https://buymeacoffee.com/scubasteve2365).

## Qué necesitas

- La versión de Steam de Prince of Persia: The Lost Crown, con tu cuenta de Ubisoft iniciada (el juego la necesita)
- Un visor VR de PC con un runtime OpenXR. Se han probado dos:
  - SteamVR, elegido como runtime OpenXR (ajustes de SteamVR, OpenXR)
  - VDXR de Virtual Desktop, para visores como Meta Quest 3
- Un mando (tipo Xbox; los de PlayStation mediante Steam Input) o los mandos de tu visor (ver más abajo)

## Instalación

1. Descomprime la release donde quieras.
2. Haz doble clic en `Install LostCrownVR.bat` y escribe 1. Encuentra el juego a través de Steam.
3. Abre SteamVR o conecta Virtual Desktop y arranca el juego desde Steam. La VR empieza sola.

Para desinstalar, ejecuta el mismo .bat y escribe 2. No se modifica ningún fichero del juego.

Si otro mod ya usa `winhttp.dll` en la carpeta del juego, el instalador lo renombra a `winhttp_chain.dll` y este mod lo carga primero, así funcionan los dos. Al desinstalar se deja como estaba.

El mod no está firmado, así que Windows puede avisarte al abrir el .bat. Es texto plano: puedes leerlo antes.

Si el juego se queda en plano, abre el menú (clic en el stick izquierdo o Insert). Te dice si la VR no arrancó y por qué. Si no hay runtime OpenXR elegido y tienes SteamVR instalado, el mod usa SteamVR para este juego. No se cambia nada en tu PC.

## Ajustes

Haz clic en el stick izquierdo para abrir o cerrar el menú en el visor, o pulsa Insert en el teclado. El menú está en castellano o inglés (fila Idioma de la pestaña MENÚ); la primera vez sigue el idioma de Windows. El juego se pausa y no recibe controles mientras está abierto. LB y RB (Re Pág y Av Pág) cambian de pestaña, arriba y abajo eligen un ajuste, izquierda y derecha lo cambian, A (Intro) acepta y B (Esc) cierra. Cada fila tiene una explicación corta abajo del menú. El menú usa la fuente y los gráficos del propio juego.

### Escenario

| Ajuste | Qué hace |
|---|---|
| Distancia y tamaño del escenario | Dónde flota el escenario y lo grande que es |
| Profundidad | La fuerza del 3D. Más alto hace el mundo más profundo y más pequeño |
| Relieve hacia ti | Acerca al Príncipe y más parte de la escena hacia ti, y suaviza los fondos lejanos. Por defecto 100% |
| Ajuste de bordes | En los bordes izquierdo y derecho del escenario, cada ojo muestra solo lo que ven los dos ojos. Lo que solo vería un ojo se oculta con el color de Alrededor. Activado por defecto |
| Recentrar | Vuelve a poner el escenario y el menú delante de ti. El recentrado de tu visor hace lo mismo |

### Imagen

| Ajuste | Qué hace |
|---|---|
| Resolución | 100% iguala la densidad de píxeles de tu visor en el escenario. Se aplica la próxima vez que abras el juego |
| Nitidez | Bordes más nítidos. 0% lo desactiva. Por defecto 100% |
| Imagen | Auto elige Fija en Virtual Desktop y Panel flotante en lo demás. Fija dibuja el escenario en la vista de cada ojo y no se mueve con Virtual Desktop. Panel flotante puede verse algo más nítido, pero Virtual Desktop lo deforma al girar la cabeza |
| Alrededor | Lo que ves alrededor del escenario. Negro es el aspecto original. Verde lo llena de verde puro para el passthrough por croma de Virtual Desktop, y verás tu habitación alrededor del juego. Transparente pide al software del visor que muestre tu habitación, si lo ofrece; si no, negro |

### Menú

![Pestaña MENÚ con la fila Idioma](docs/menu-language-es.webp)

| Ajuste | Qué hace |
|---|---|
| Tamaño, altura y distancia del menú | Dónde flota este menú. El escenario no cambia |
| Idioma | Castellano o inglés |
| Valores por defecto | Devuelve todos los ajustes a sus valores iniciales, controles VR incluidos (el idioma se mantiene) |
| Cerrar | Cierra el menú |

## Mandos VR

![Distribución de los mandos VR](docs/controls-es.webp)

Los mandos del visor funcionan como un mando: el mod los lee con OpenXR y pulsa las teclas y botones del ratón que el propio juego asigna a cada botón del mando en la pantalla en que estés (lee la configuración de controles del juego mientras se ejecuta y la guarda en `LostCrownVR\bindings.json`). Solo pulsa teclas cuando la ventana del juego está en primer plano. El menú VR los lee como un mando. Un mando real sigue funcionando a la vez.

Distribución por defecto mientras juegas:

| Mando VR | Acción |
|---|---|
| A | Saltar |
| B | Espada |
| X | Disparo |
| Y | Poderes |
| Grip derecho | Esquivar / deslizar (Mayúscula) |
| Grip izquierdo | Poción (Q) |
| Gatillo izquierdo | Teletransporte |
| Gatillo derecho | Bloquear |
| Stick izquierdo | Moverse (clic: abre el menú VR) |
| Stick derecho | Cámara |
| Botón menú izquierdo | Menú del juego |

En los menús del juego se mantiene la distribución normal: A acepta y B vuelve.

Cambia lo que hace cada botón en la pestaña **CONTROLES VR** del menú VR, o en la sección `[Controls]` de `LostCrownVR\LostCrownVR.ini`: cada botón VR indica el botón del mando cuya acción hace al jugar (por ejemplo `B=X`).

![Pestaña CONTROLES VR](docs/menu-vr-controls-es.webp)

Los avisos del juego muestran el botón VR que tienes que pulsar para cada acción, en lugar de teclas:

![Aviso del juego con el botón A](docs/prompt-vr-button.webp)

`PadPrompts=0` en la sección `[VR]` vuelve a mostrar teclas.

Hay asignaciones propuestas para Meta Touch, Valve Index (X / Y son A / B del mando izquierdo; los trackpads apretados son Start y Back), Windows Mixed Reality y Vive (básico). SteamVR permite cambiarlas para el juego. La vibración del juego va a los mandos.

`Controllers=0` en la sección `[VR]` del ini desactiva los mandos VR. `Controllers=2` los añade al juego como un mando (experimental: el juego lo lee mal). Las líneas del log que empiezan por `CONTROLLERS` y `KEYS` muestran lo que se ha detectado.

## Ajustes del juego

Mientras la VR está activa, el mod mantiene desactivados la sincronización vertical y el límite de fotogramas del juego, porque marca el ritmo según tu visor, y apaga los efectos de pantalla que quedan mal en VR: bloom, viñeta, aberración cromática, profundidad de campo, desenfoque de movimiento, grano y oclusión ambiental. Tus ajustes del juego no se cambian.

## Consejos de rendimiento

- **Primero, el throttling de SteamVR.** En Ajustes de SteamVR, Vídeo, Ajustes de vídeo por aplicación, elige el juego, pon **Throttling Behavior** en **Fixed** a la frecuencia de tu visor y desactiva **Motion Smoothing**.
- **72 o 90 Hz son suficientes.** El juego es ligero y su velocidad se mantiene a 72, 90 y 120 Hz.

## Conviene saber

- El juego necesita tu cuenta de Ubisoft iniciada. El mod bloquea las peticiones web que hace el código del juego; la conexión propia de Ubisoft Connect queda fuera del juego y no se toca. No uses funciones en línea con el mod.
- A veces Ubisoft Connect se detiene al arrancar el juego (su log dice "Cannot switch modes after logging in") y no aparece nada. Es el lanzador de Ubisoft, no el mod: espera un minuto y vuelve a abrir el juego.
- El HUD del juego va sobre el escenario. Los vídeos de la historia se ven en el escenario en 3D.
- Probado con un Pimax mediante SteamVR y con un Meta Quest 3 mediante VDXR de Virtual Desktop, con gráficas NVIDIA. Los mandos VR se han probado en Meta Quest 3 con Virtual Desktop. Otros visores y gráficas deberían funcionar con OpenXR, pero no se han probado.
- Si algo falla, el log es `LostCrownVR.log` en la carpeta del juego. Adjúntalo al abrir una incidencia.

## Compilar desde el código

Necesitas las herramientas de C++ de Visual Studio con CMake, el [cargador OpenXR](https://github.com/KhronosGroup/OpenXR-SDK-Source/releases) 1.1.65 de Khronos para Windows, el código de [MinHook](https://github.com/TsudaKageyu/minhook), [Dear ImGui](https://github.com/ocornut/imgui) 1.93 y la fuente [Jost](https://fonts.google.com/specimen/Jost) (la fuente de respaldo del menú).

```
cmake -S . -B out -A x64 -DOPENXR_DIR=<carpeta del cargador OpenXR> -DMINHOOK_DIR=<carpeta de MinHook> -DIMGUI_DIR=<carpeta de imgui> -DFONTS_DIR=<carpeta con Jost.ttf>
cmake --build out --config Release
```

El resultado queda en `..\build`. `install\make_package.py` genera el zip de la release.

## Créditos

Mod original de scubasteve2365: [LostCrownVR](https://github.com/scubasteve2365/LostCrownVR), con licencia MIT. Construido con el [cargador OpenXR](https://github.com/KhronosGroup/OpenXR-SDK-Source) de Khronos (Apache-2.0), [MinHook](https://github.com/TsudaKageyu/minhook) (BSD-2) y [Dear ImGui](https://github.com/ocornut/imgui) (MIT). Fuente: Jost (SIL OFL 1.1). El resto de créditos están en el [README en inglés](README.md#credits) y las licencias en el zip de la release.

Es un mod de aficionados, no hecho ni aprobado por Ubisoft. No contiene ficheros del juego.
