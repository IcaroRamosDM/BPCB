# BPCB · Primeiro teste sem placa

[Compilação no Linux](README.md#compilar-no-linux) · [English](#english) · [Español](#español)

## Português brasileiro

Na tela inicial, escolha **Português (BR)**, **English** ou **Español** no topo. O BPCB lembra a escolha. Salve o trabalho antes de escolher **Reabrir agora**, ou selecione **Depois** para aplicar o idioma na próxima abertura. Use **?** ou **F1** para consultar a ajuda e os contatos do autor.

1. Abra `./trabalho/build/bancada_pcb` sem conectar a placa ou o adaptador.
2. Em **Laboratório → Protocolos UART**, escolha **Quadro binário** no campo **Protocolo** e role até **Editar formato binário**.
3. Selecione **Importar formato…** e abra o [exemplo UART](examples/communication/UART_Quadro.formato.json). Use os bytes `AA 55 C4 09 E4 0C 01 BD` e clique em **Decodificar prévia**.
4. Confira a temperatura de **25 °C**, a tensão de **3,3 V** e o estado **1**. Troque o último byte por `BC` e confirme a falha de verificação da soma. Restaure `BD` e decodifique novamente.

A prévia só usa memória. Para observar um teste completo, instale o pacote local `Demonstracao-V1.bancada` criado durante a compilação. Abra a bancada e clique em **Iniciar teste**. Com 12 V e 1.000 Ω, o resultado simulado é **12 mA**. O histórico só é gravado se você marcar **Guardar resultado** antes de iniciar.

Para uma única abertura, use `./trabalho/build/bancada_pcb --lang pt-BR`. O executor de linha de comando aceita a mesma opção antes da operação. Por exemplo, `./trabalho/build/bancada-core --lang pt-BR comm-catalog` lista os adaptadores sem transmitir. Os códigos disponíveis são `pt-BR`, `en` e `es`. A variável de ambiente `BPCB_LANG` também é aceita. A opção de linha de comando tem prioridade.

A interface e os títulos dos relatórios seguem o idioma selecionado. Nomes, anotações, registros anteriores, campos de arquivos e textos fornecidos por outros pacotes ou dispositivos permanecem no idioma de origem. Instale apenas pacotes confiáveis. Um arquivo `.bancada` pode conter código executável.

[Guia de quadros](docs/WORKBENCH.md) · [BPCB Studio](https://github.com/IcaroRamosDM/BPCB-Studio)

## English

On the home screen, choose **English**, **Español** or **Português (BR)** from the top bar. BPCB remembers your choice. Save your work before selecting **Reopen now**, or select **Later** to switch on the next launch. The confirmation dialog uses the current language. Use **?** or **F1** for help and contact details.

1. [Build on Linux](README.md#english) and run `./trabalho/build/bancada_pcb --lang en`. Leave the board and adapter disconnected.
2. Open **Laboratory → UART protocols**. Select **Binary frame** under **Protocol**. Scroll to **Edit binary format…**.
3. Click **Import format…** and open the [UART example](examples/communication/UART_Quadro.formato.json). Enter `AA 55 C4 09 E4 0C 01 BD` and click **Decode preview**.
4. Expect **25 °C**, **3.3 V** and status **1**. Replace the final byte with `BC` to trigger a checksum failure. Restore `BD` and decode again.

This preview only uses memory. For a complete simulation, install the local `Demonstracao-V1.bancada` file produced by the build. Open the bench and choose **Start test**. At 12 V and 1,000 Ω, expect **12 mA**. Recording is off unless you select **Save result** before starting.

Run `./trabalho/build/bancada-core --lang en comm-catalog` to list adapters without transmitting. Both programs accept `--lang` for one launch. It takes precedence over `BPCB_LANG` and the saved setting. Valid codes are `pt-BR`, `en` and `es`. Interface text and report headings follow the selected language. Names, notes, prior records, file fields and messages supplied by other packages or devices remain as provided. Install only trusted `.bancada` files because they can contain executable code.

## Español

En la pantalla inicial, elija **Español**, **English** o **Português (BR)** en la barra superior. BPCB recuerda el idioma. Guarde los datos antes de elegir **Volver a abrir** o pulse **Más tarde** para aplicar el cambio en la próxima apertura. El aviso aparece en el idioma actual. Use **?** o **F1** para consultar la ayuda y el contacto del autor.

1. [Compile en Linux](README.md#español) y abra `./trabalho/build/bancada_pcb --lang es` sin conectar la placa ni el adaptador.
2. Abra **Laboratorio → Protocolos UART**. Elija **Trama binaria** en **Protocolo** y desplácese hasta **Editar formato binario…**.
3. Pulse **Importar formato…** y abra el [ejemplo UART](examples/communication/UART_Quadro.formato.json). Introduzca `AA 55 C4 09 E4 0C 01 BD` y pulse **Decodificar vista previa**.
4. Compruebe **25 °C**, **3,3 V** y estado **1**. Cambie el último byte por `BC` para provocar un fallo en la suma de comprobación. Restaure `BD` y vuelva a decodificar.

La vista previa solo usa memoria. Para una simulación completa, instale el archivo local `Demonstracao-V1.bancada` generado al compilar. Abra el banco y pulse **Iniciar prueba**. Con 12 V y 1.000 Ω, se esperan **12 mA**. El historial solo se guarda al marcar **Guardar resultado** antes de iniciar.

Ejecute `./trabalho/build/bancada-core --lang es comm-catalog` para consultar los adaptadores sin transmitir. Ambos programas aceptan `--lang` para una apertura. Esta opción tiene prioridad sobre `BPCB_LANG` y el idioma guardado. Los códigos son `pt-BR`, `en` y `es`. La interfaz y los títulos de los informes siguen el idioma elegido. Se conservan los nombres, notas, registros anteriores, campos de archivos y mensajes de otros paquetes o dispositivos. Instale solo archivos `.bancada` de confianza porque pueden contener código ejecutable.
