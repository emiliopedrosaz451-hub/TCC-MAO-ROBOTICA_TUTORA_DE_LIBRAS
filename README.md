# TCC-MAO-ROBOTICA_TUTORA_DE_LIBRAS
Trabalho de Conclusão de Curso (TCC) > Instituição: Instituto Federal de Minas Gerais - Campus Itabirito Autores: Diogo Eduardo Vasconcelos Wales, Emilio Pedrosa de Figueiredo, Higor Luan de Castro Pena, Kaique Pinheiro Soares. Orientadores: Prof. Wiliam Caneschi ( IFMG ),  Prof. Leandro Sousa Vidigal.









Este repositório reúne o código-fonte embarcado (`firmware`) e a documentação técnica do protótipo de mão robótica tutora de Libras desenvolvido no TCC, composto por uma luva sensorial com cinco potenciômetros e uma mão robótica articulada acionada por cinco servomotores via Arduino Mega.
# Pinagem e Ligações Elétricas — Arduino Mega

---

Este documento detalha o mapeamento de entradas e saídas utilizadas no firmware do protótipo de mão robótica tutora de Libras no **Arduino Mega**.

---

## 1. Sensores da Luva (Potenciômetros)

---

Os cinco potenciômetros acoplados à luva são lidos como entradas analógicas, correspondendo aos dedos na seguinte ordem:

| Dedo | Índice no Código | Pino Analógico (Arduino Mega) | Limite Aberto (ADC) | Limite Fechado (ADC) |
| :--- | :---: | :---: | :---: | :---: |
| **Polegar** | `0` | `A0` | `818` | `564` |
| **Indicador** | `1` | `A1` | `1022` | `636` |
| **Médio** | `2` | `A2` | `923` | `652` |
| **Anelar** | `3` | `A3` | `964` | `594` |
| **Mínimo** | `4` | `A4` | `1022` | `635` |

---

## 2. Atuadores da Mão Robótica (Servomotores)

---

Os cinco servomotores são controlados via biblioteca `Servo.h` com deslocamento gradual e faixas angulares configuradas no código:

| Dedo | Índice no Código | Pino PWM (Arduino Mega) | Ângulo Aberto | Ângulo Fechado |
| :--- | :---: | :---: | :---: | :---: |
| **Polegar** | `0` | Pino `3` | `15°` | `110°` |
| **Indicador** | `1` | Pino `5` | `25°` | `120°` |
| **Médio** | `2` | Pino `6` | `50°` | `160°` |
| **Anelar** | `3` | Pino `9` | `0°` | `140°` |
| **Mínimo** | `4` | Pino `10` | `15°` | `120°` |

---

## 3. Botão de Controle e Comunicação Serial

---

* **Botão de Gravação (`PINO_BOTAO`):** conectado ao **Pino `2`**, responsável por iniciar a captura de `3,0 s`.

* **Interface Serial:** comunicação via USB a para envio de comandos, nomes de letras ou identificação dos movimentos gravados.

* **Alimentação:** mantenha o **GND** comum entre o Arduino Mega, os potenciômetros e a fonte externa dos servomotores (evitando alimentar vários servos diretamente pelo regulador da placa).
* ---

## Lógica de Funcionamento

---

O sistema opera controlado por **Arduino Mega** via botão e Monitor Serial, alternando entre `MODO_ESPERA` e `MODO_AGUARDANDO_NOME`.

* **Execução por letra (`LetraDefinitiva` / `PassoLetra`):** ao receber o nome de uma letra calibrada via Serial, executa os passos em ordem com movimentação suave e pausas entre etapas para evitar encavalo mecânico.

* **Gravação e reprodução temporal:** ao pressionar o botão no pino `2`, captura os valores dos cinco potenciômetros da luva por `3,0 s` (`50` quadros a cada `60 ms`), salva o movimento na RAM após informar o nome via Serial e permite reproduzi-lo depois.

* **Comandos rápidos:** `LISTAR` exibe os sinais e letras disponíveis, `ABRIR` retorna a mão para a posição aberta e `LIMPAR` apaga os movimentos gravados na RAM.

---

## Instruções de Uso

---

* Abra o código na **Arduino IDE**, selecione a placa **Arduino Mega or Mega 2560** e faça o upload.

* Abra o **Monitor Serial** a **9600 baud** e envie o nome de uma letra cadastrada para testar a execução sequencial.

* Para gravar um gesto, pressione o botão no pino `2`, realize o movimento durante os `3,0 s` e digite o nome do sinal quando solicitado no Monitor Serial.
