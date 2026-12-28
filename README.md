# BPCB

[![Checks](https://github.com/IcaroRamosDM/BPCB/actions/workflows/checks.yml/badge.svg)](https://github.com/IcaroRamosDM/BPCB/actions/workflows/checks.yml)

Executor de testes para PCBs, com pacotes `.bancada`, interface gráfica e ferramentas de comunicação. Os pacotes podem ser produzidos pelo [BPCB Studio](https://github.com/IcaroRamosDM/BPCB-Studio).

A versão 0.16.4 abre pacotes de teste, registra medições e exporta relatórios. Na bancada, o BPCB pode comunicar por I²C, SPI, UART ou JTAG. Para experimentar a interface sem conectar uma placa, abra a demonstração em simulação.

[Primeiro teste sem placa](HOW_TO_USE.md) · [English](#english) · [Español](#español) · [Direitos e contato](LICENSE.txt)

Ao comparar bytes, o programa informa resultado inconclusivo se os dados esperados, os recebidos ou a máscara contiverem um caractere nulo no meio do texto. Confira o campo completo antes de repetir a simulação.

As margens de tolerância incluem os valores exatamente sobre o limite. O programa preserva a diferença entre leituras de sinais opostos mesmo quando uma delas é muito pequena diante da outra.

## Executar o divisor resistivo

No [BPCB Studio](https://github.com/IcaroRamosDM/BPCB-Studio), abra o exemplo do divisor, salve o projeto e exporte o arquivo `.bancada`. No BPCB, clique em **Instalar bancada** e escolha o pacote que acabou de criar. Selecione **Resistência por divisor**. Confira **Simulação · Sem hardware** e clique em **Iniciar teste**. Com 5 V na entrada e 2,5 V no ponto central, o resultado esperado é **1.000 Ω**.

![BPCB com o divisor resistivo em simulação e o histórico desativado](docs/divisor.png)

**Guardar resultado** começa desmarcado. Para investigar uma comparação de bytes, abra **Laboratório** e use a simulação de comparação. Se a máscara ignorar o bit que mudou, o resultado pode ser aprovado. Se a máscara não selecionar nenhum bit, a comparação fica inconclusiva.

## Compilar no Linux

Requer Python 3.12+, CMake 3.20+, compiladores C17/C++17 e as bibliotecas de
desenvolvimento listadas no instalador. Em Debian/Ubuntu, revise e execute:

```sh
bash scripts/instalar-dependencias.sh
bash scripts/compilar.sh
./trabalho/build/bancada_pcb
```

O primeiro build baixa FLTK 1.4.5 de sua publicação oficial e confere SHA-256.
Dependências e builds ficam em pastas locais ignoradas pelo Git. Para uso offline,
coloque `fltk-1.4.5-source.tar.gz` oficial em `dependencias/downloads/` antes do build.

Para usar uma instalação FLTK 1.4 existente:

```sh
cmake -S . -B trabalho/build -DFLTK_DIR=/caminho/share/fltk -DCMAKE_BUILD_TYPE=Debug
cmake --build trabalho/build -j2
ctest --test-dir trabalho/build --output-on-failure -j1
```

## Usar na bancada

Selecione o adaptador, confira a pinagem e a tensão lógica da sua placa e revise a configuração antes de transmitir. O histórico de medições começa desativado. Instale apenas pacotes `.bancada` de procedência conhecida, pois contêm código executável.

[Adaptadores e conexões](docs/COMUNICACAO.md) · [Laboratório](docs/LABORATORIO.md) · [Preparar um teste](docs/WORKBENCH.md)

## English

On Debian or Ubuntu, review the dependencies in `scripts/instalar-dependencias.sh` before running `bash scripts/instalar-dependencias.sh` and `bash scripts/compilar.sh` from the project root. The build script verifies the FLTK download, compiles the application and runs the offline tests.

BPCB runs PCB test packages created with [BPCB Studio](https://github.com/IcaroRamosDM/BPCB-Studio). Use the simulator to inspect results without connecting a board.

Run `./trabalho/build/bancada_pcb`. For the example pictured above, use **Instalar bancada** to install the resistor divider package you exported yourself. Check that simulation is selected. Select **Iniciar teste** and enter 5 V and 2.5 V when asked. The expected result is **1,000 Ω**. Results are saved only if you enable **Guardar resultado**.

A `.bancada` package can contain executable code. Install only packages you trust. To try a UART frame without installing a package, follow the [first test](HOW_TO_USE.md#english).

[Rights and permissions](LICENSE.txt)

## Español

En Debian o Ubuntu, revisa las dependencias en `scripts/instalar-dependencias.sh`. Desde la raíz del proyecto, ejecuta `bash scripts/instalar-dependencias.sh` y después `bash scripts/compilar.sh`. El proceso verifica la descarga de FLTK, compila el programa y ejecuta las pruebas sin hardware.

BPCB ejecuta pruebas de placas preparadas en [BPCB Studio](https://github.com/IcaroRamosDM/BPCB-Studio). El simulador permite examinar los resultados sin conectar una placa.

Abre `./trabalho/build/bancada_pcb`. Para reproducir el ejemplo de la imagen, elige **Instalar bancada** e instala el paquete del divisor que exportaste. Confirma el modo de simulación. Pulsa **Iniciar teste** e introduce 5 V y 2,5 V cuando se soliciten. El resultado esperado es **1.000 Ω**. Activa **Guardar resultado** solo si quieres conservar el registro.

Los paquetes `.bancada` pueden incluir código ejecutable. Instala únicamente paquetes de confianza. Para probar una trama UART sin instalar un paquete, sigue la [primera prueba](HOW_TO_USE.md#español).

[Derechos y permisos](LICENSE.txt)

## Autor

**Icaro Ramos Rodrigues dos Santos**<br>
Engenheiro Eletrônico

Embedded Systems | Firmware | C | C++ | Python | Dart | Assembly | Hardware Design | PCB Design | STM32 | ARM Cortex-M | Linux | Windows | RISC-V | Verilog | SystemVerilog | UVM | Design Verification | Instrumentation | Signal Processing | Qt | FLTK

GitHub: [IcaroRamosDM](https://github.com/IcaroRamosDM)<br>
LinkedIn: [icaro-ramos-r](https://www.linkedin.com/in/icaro-ramos-r/)<br>
[icaroelt@gmail.com](mailto:icaroelt@gmail.com)
