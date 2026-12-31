# Byte Pocket Pet

**Tu pequeña rana de bolsillo.** Mascota virtual para el iPod Mini de segunda generación, con Rockbox **4.0** (pantalla 138×110 px). Desde un huevito hasta una rana adulta, Byte se desarrolla según tus cuidados.

![Byte Pocket Pet: etapas y acciones](assets/byte-pocket.png)

## Descargar

[**Byte Pocket Pet 1.1 — iPod Mini 2G / Rockbox 4.0**](https://github.com/SlowBytes28/Byte-Pocket-Pet/raw/refs/heads/main/releases/Byte_Pocket_Pet_1.1_iPod_Mini2G_Rockbox4.0.zip)

Este paquete contiene únicamente el plugin ARM para el iPod físico (target 21, API 273), sus fuentes y documentación. No incluye compilaciones del simulador, firmware, bootloader, datos de partidas ni música. Es una versión de prueba; aún falta confirmarla en hardware físico.

## Jugá y cuidá a Byte

- Eclosión y cinco etapas de crecimiento: huevos, renacuajo, renacuajo con patas, rana joven y adulta.
- Alimentación acorde a la etapa, nutrición, peso, higiene, ánimo y energía.
- Animaciones de movimiento, cuidados y estados de ánimo; luz visible y descanso.
- Minijuegos con colisiones, puntaje y reacciones.
- Guardado local compatible con v1.0. Al volver, Byte calcula el tiempo transcurrido; no corre un proceso en segundo plano.

## Instalación

1. Descomprimí el ZIP, copiá la carpeta `.rockbox` a la raíz del iPod y **fusioná** con la existente. No borres el firmware ni las partidas.
2. Expulsá el iPod de forma segura.
3. Plugins → Games → byte_pet.

Rueda: elegir; SELECT: aceptar o saltar; MENU: volver y guardar/salir desde inicio; PLAY: reloj. Los controles y el texto del juego están en español.

### Guía ilustrada de instalación

Esta animación muestra el recorrido para el iPod Mini 2G con Rockbox. La prueba física permanece pendiente.

![Guía ilustrada: extraer ZIP ARM, fusionar .rockbox en raíz del iPod Mini 2G, expulsar y abrir Plugins → Games → byte_pet. Prueba física pendiente.](assets/byte-pocket-pet-instalacion.gif)

## Código y licencia

Código GPL-2.0-or-later ([COPYING](COPYING.txt)). Las fuentes del plugin y sprites propios se encuentran en [Source/](Source/), y la guía de compilación en [BUILD.md](BUILD.md).

Motor: 42 comprobaciones y 500.000 transiciones en las pruebas originales. La cabecera de la compilación iPod 4.0 se verificó; las imágenes de documentación son capturas del simulador con datos de prueba, no una validación en hardware físico.

[Más fotogramas de prueba](assets/qa-screens.png). Proyecto independiente de SlowBytes28; sin afiliación a Apple, Bandai o Rockbox.
