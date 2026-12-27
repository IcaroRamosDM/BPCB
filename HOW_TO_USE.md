# BPCB 0.16.2 · Primeiro teste sem placa

[Compilação no Linux](README.md#compilar-no-linux) · [English](#english) · [Español](#español)

## Português brasileiro

1. Na raiz do projeto, abra `./trabalho/build/bancada_pcb`. Deixe a placa e o adaptador desconectados.
2. Abra **Laboratório → Protocolos UART → Quadro binário → Editar formato binário**.
3. Importe o [formato de exemplo](examples/communication/UART_Quadro.formato.json).
   Use os bytes `AA 55 C4 09 E4 0C 01 BD` na prévia do editor.
4. Confira a temperatura de **25 °C**, a tensão de **3,3 V** e o estado **1**.
   Troque o último byte por `BC`. O quadro deve falhar na verificação da soma.
   Volte a `BD` para recuperar o exemplo.

A prévia usa dados em memória. Para entender os campos, leia o [guia de quadros](docs/WORKBENCH.md).
O [BPCB Studio](https://github.com/IcaroRamosDM/BPCB-Studio) permite editar e simular uma sequência inteira.

## English

Build on Linux using the [README](README.md). Run `./trabalho/build/bancada_pcb`
without a board. Open **Laboratório → Protocolos UART → Quadro binário → Editar
formato binário** and import the [sample format](examples/communication/UART_Quadro.formato.json).
Preview `AA 55 C4 09 E4 0C 01 BD` in memory. Expect **25 °C**, **3.3 V** and
status **1**. Replace the final byte with `BC` to trigger a checksum error.
Restore `BD` to try again.

## Español

Sigue las instrucciones de [compilación en Linux](README.md) y abre
`./trabalho/build/bancada_pcb` sin conectar la placa. En **Laboratório →
Protocolos UART → Quadro binário → Editar formato binário**, importa el
[formato de ejemplo](examples/communication/UART_Quadro.formato.json).
Previsualiza `AA 55 C4 09 E4 0C 01 BD` en memoria. Comprueba **25 °C**,
**3,3 V** y estado **1**. Cambia el último byte a `BC` para comprobar el
error de suma. Vuelve a poner `BD` para recuperar el ejemplo.
