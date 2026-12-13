#include <Servo.h>

const uint8_t NUM_DEDOS = 5;
const uint8_t MAX_PASSOS_LETRA = 10;

const uint8_t pinosPot[NUM_DEDOS]   = {A0, A1, A2, A3, A4};
const uint8_t pinosServo[NUM_DEDOS] = {3, 5, 6, 9, 10};
const uint8_t PINO_BOTAO = 2;

const uint8_t ORDEM_PADRAO_ABRIR[NUM_DEDOS]  = {1, 0, 2, 3, 4};
const uint8_t ORDEM_PADRAO_FECHAR[NUM_DEDOS] = {0, 1, 2, 3, 4};

const unsigned long TEMPO_PREPARO_MS       = 1500;
const unsigned long INTERVALO_QUADRO_MS    = 60;
const unsigned long DEBOUNCE_BOTAO_MS      = 50;
const unsigned long INTERVALO_PASSO_MS     = 25;
const unsigned long INTERVALO_SEQUENCIA_MS = 250;
const unsigned long TIMEOUT_SERIAL_MS      = 120;

const uint8_t NUM_QUADROS       = 50;
const uint8_t PASSO_SUAVE_GRAUS = 2;

const int LIMITE_ABERTO[NUM_DEDOS]  = {818, 1022, 923, 964, 1022};
const int LIMITE_FECHADO[NUM_DEDOS] = {564,  636, 652, 594,  635};

const uint8_t ANGULO_ABERTO[NUM_DEDOS]  = { 15,  25,  50,   0,  15};
const uint8_t ANGULO_FECHADO[NUM_DEDOS] = {110, 120, 160, 140, 120};

// =========================================================================
// LOGICA PROPRIA POR LETRA
// Indices dos dedos: 0 = Polegar | 1 = Indicador | 2 = Medio | 3 = Anelar | 4 = Minimo
// Cada entrada em passos[] e {indiceDedo, anguloAlvo}, executada na ordem exata
// =========================================================================
struct PassoLetra {
  uint8_t dedo;
  uint8_t anguloAlvo;
};

struct LetraDefinitiva {
  const char* nome;
  uint8_t numPassos;
  PassoLetra passos[MAX_PASSOS_LETRA];
};

const LetraDefinitiva LETRAS_DEFINITIVAS[] = {
  // "ABERTA": abre Indicador (1) primeiro, depois Polegar (0) e os demais ({5, 15, 50, 140, 15})
  {
    "ABERTA",
    5,
    {
      {0, 15},
      {1, 25},
      {2, 50},
      {3, 0},
      {4, 15}
    }
  },
  // "FECHADA": fecha Polegar (0) primeiro, depois Indicador (1) e os demais ({80, 120, 160, 0, 120})
  {
    "FECHADA",
    5,
    {
      {1, 120},
      {2, 160},
      {3, 140},
      {4, 120},
      {0, 80}
    }
  },
  // "L": Polegar (5°) e Indicador (15°) abertos; Medio (160°), Anelar (0°) e Minimo (120°) fechados
  {
    "L",
    5,
    {
      {1, 25},
      {0, 15},
      {2, 160},
      {3, 140},
      {4, 120}
    }
  },
  {
    "B",
    5,
    {
      {1, 25},
      {2, 50},
      {3, 0},
      {4, 15},
      {0, 80}
    }
  },
  {
    "A",
    5,
    {
      {0, 45},
      {1, 120},
      {2, 160},
      {3, 140},
      {4, 120}
    }
  },
  {
    "W",
    5,
    {
      {0, 80},
      {4, 120},
      {2, 50},
      {3, 0},
      {1, 25}
    }
  },
  {
    "V",
    5,
    {
      {0, 80},
      {4, 120},
      {2, 50},
      {3, 140},
      {1, 25}
    }
  },
  {
    "F",
    5,
    {
      {0, 55},
      {1, 60},
      {2, 50},
      {3, 0},
      {4, 15}
    }
  },
  {
    "O",
    5,
    {
      {0, 110},
      {1, 100},
      {2, 130},
      {3, 47},
      {4, 90}
    }
  },
  {
    "D",
    5,
    {
      {1, 25},
      {0, 90},
      {2, 160},
      {3, 140},
      {4, 120}
    }
  },
  {
    "G",
    5,
    {
      {2, 160},
      {3, 140},
      {4, 120},
      {0, 55},
      {1, 25}
    }
  },
  {
    "I",
    5,
    {
      {1, 120},
      {0, 80},
    
      {2, 160},
      {3, 140},
      {4, 15}
    }
  },
  {
    "Y",
    5,
    {
      {1, 120},
      {2, 160},
      {3, 133},
      {0, 15},
      {4, 15}
    }
  }
};

const uint8_t TOTAL_LETRAS_DEFINITIVAS =
  sizeof(LETRAS_DEFINITIVAS) / sizeof(LETRAS_DEFINITIVAS[0]);

struct MovimentoLibras {
  char nome[10];
  uint8_t quadros[NUM_QUADROS][NUM_DEDOS];
};

const uint8_t MAX_SINAIS = 26;
MovimentoLibras bancoDeSinais[MAX_SINAIS];
uint8_t totalSinaisSalvos = 0;

uint8_t anguloAtualServo[NUM_DEDOS];

enum EstadoSistema {
  MODO_ESPERA,
  MODO_AGUARDANDO_NOME
};

EstadoSistema estadoAtual = MODO_ESPERA;
Servo servosDedos[NUM_DEDOS];

bool estadoEstavelBotao = HIGH;
bool ultimaLeituraBotao = HIGH;
unsigned long tempoMudancaBotao = 0;

char bufferSerial[20];
uint8_t indiceSerial = 0;
unsigned long tempoUltimoCharSerial = 0;

uint16_t lerPotMediaRapida(uint8_t indice) {
  analogRead(pinosPot[indice]);
  delayMicroseconds(80);

  uint32_t soma = 0;
  for (uint8_t n = 0; n < 8; n++) {
    soma += analogRead(pinosPot[indice]);
  }
  return (uint16_t)(soma / 8);
}

uint8_t limitarAnguloDedo(uint8_t indice, int angulo) {
  int menor = min((int)ANGULO_ABERTO[indice], (int)ANGULO_FECHADO[indice]);
  int maior = max((int)ANGULO_ABERTO[indice], (int)ANGULO_FECHADO[indice]);
  return (uint8_t)constrain(angulo, menor, maior);
}

uint8_t converterPotParaAngulo(uint8_t indice, uint16_t valorADC) {
  int limAberto = LIMITE_ABERTO[indice];
  int limFechado = LIMITE_FECHADO[indice];

  int adcMin = min(limAberto, limFechado);
  int adcMax = max(limAberto, limFechado);
  int valorLimitado = constrain((int)valorADC, adcMin, adcMax);

  int anguloBruto = map(
    valorLimitado,
    limAberto,
    limFechado,
    ANGULO_ABERTO[indice],
    ANGULO_FECHADO[indice]
  );

  return limitarAnguloDedo(indice, anguloBruto);
}

void sincronizarBotao() {
  bool estado = digitalRead(PINO_BOTAO);
  estadoEstavelBotao = estado;
  ultimaLeituraBotao = estado;
  tempoMudancaBotao = millis();
}

bool verificarCliqueBotao(unsigned long agora) {
  bool leitura = digitalRead(PINO_BOTAO);
  if (leitura != ultimaLeituraBotao) {
    ultimaLeituraBotao = leitura;
    tempoMudancaBotao = agora;
  }
  if ((agora - tempoMudancaBotao) >= DEBOUNCE_BOTAO_MS) {
    if (leitura != estadoEstavelBotao) {
      estadoEstavelBotao = leitura;
      if (estadoEstavelBotao == LOW) {
        return true;
      }
    }
  }
  return false;
}

void limparBufferSerial() {
  while (Serial.available() > 0) Serial.read();
  indiceSerial = 0;
}

bool finalizarBufferSerial(char* destino, uint8_t tamanhoMax) {
  if (indiceSerial == 0) return false;
  bufferSerial[indiceSerial] = '\0';

  uint8_t inicio = 0;
  while (bufferSerial[inicio] == ' ' || bufferSerial[inicio] == '\t') inicio++;

  int8_t fim = (int8_t)indiceSerial - 1;
  while (fim >= (int8_t)inicio && (bufferSerial[fim] == ' ' || bufferSerial[fim] == '\t')) fim--;

  uint8_t j = 0;
  for (int8_t k = (int8_t)inicio; k <= fim && j < tamanhoMax - 1; k++) {
    destino[j++] = (char)toupper((unsigned char)bufferSerial[k]);
  }
  destino[j] = '\0';
  indiceSerial = 0;
  return (j > 0);
}

bool lerComandoSerial(char* destino, uint8_t tamanhoMax, unsigned long agora) {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') return finalizarBufferSerial(destino, tamanhoMax);
    if (indiceSerial < sizeof(bufferSerial) - 1) bufferSerial[indiceSerial++] = c;
    tempoUltimoCharSerial = agora;
  }
  if (indiceSerial > 0 && (agora - tempoUltimoCharSerial >= TIMEOUT_SERIAL_MS)) {
    return finalizarBufferSerial(destino, tamanhoMax);
  }
  return false;
}

void moverServoSuave(uint8_t indice, uint8_t anguloAlvo) {
  uint8_t alvoSeguro = limitarAnguloDedo(indice, anguloAlvo);
  while (anguloAtualServo[indice] != alvoSeguro) {
    int diferenca = (int)alvoSeguro - (int)anguloAtualServo[indice];
    if (diferenca > PASSO_SUAVE_GRAUS) {
      anguloAtualServo[indice] += PASSO_SUAVE_GRAUS;
    } else if (diferenca < -PASSO_SUAVE_GRAUS) {
      anguloAtualServo[indice] -= PASSO_SUAVE_GRAUS;
    } else {
      anguloAtualServo[indice] = alvoSeguro;
    }
    servosDedos[indice].write(anguloAtualServo[indice]);
    delay(INTERVALO_PASSO_MS);
  }
}

void aplicarPosePadrao(const uint8_t alvo[NUM_DEDOS], const uint8_t ordem[NUM_DEDOS]) {
  for (uint8_t k = 0; k < NUM_DEDOS; k++) {
    uint8_t i = ordem[k];
    uint8_t alvoSeguro = limitarAnguloDedo(i, alvo[i]);
    if (anguloAtualServo[i] != alvoSeguro) {
      moverServoSuave(i, alvoSeguro);
      delay(INTERVALO_SEQUENCIA_MS);
    }
  }
}

bool executarLetraDefinitiva(const char* nomeBusca) {
  for (uint8_t l = 0; l < TOTAL_LETRAS_DEFINITIVAS; l++) {
    if (strcmp(LETRAS_DEFINITIVAS[l].nome, nomeBusca) == 0) {
      uint8_t qtdPassos = LETRAS_DEFINITIVAS[l].numPassos;
      if (qtdPassos > MAX_PASSOS_LETRA) {
        qtdPassos = MAX_PASSOS_LETRA;
      }

      Serial.print(F("Executando letra ["));
      Serial.print(LETRAS_DEFINITIVAS[l].nome);
      Serial.print(F("] com "));
      Serial.print(qtdPassos);
      Serial.println(F(" passos proprios..."));

      for (uint8_t p = 0; p < qtdPassos; p++) {
        uint8_t dedo = LETRAS_DEFINITIVAS[l].passos[p].dedo;
        if (dedo >= NUM_DEDOS) continue;

        uint8_t alvoSeguro = limitarAnguloDedo(dedo, LETRAS_DEFINITIVAS[l].passos[p].anguloAlvo);
        moverServoSuave(dedo, alvoSeguro);

        Serial.print(F("  Passo "));
        Serial.print(p + 1);
        Serial.print(F(": Dedo "));
        Serial.print(dedo);
        Serial.print(F(" -> "));
        Serial.print(anguloAtualServo[dedo]);
        Serial.println(F(" graus"));

        if (p < qtdPassos - 1) {
          delay(INTERVALO_SEQUENCIA_MS);
        }
      }

      Serial.print(F("Letra ["));
      Serial.print(LETRAS_DEFINITIVAS[l].nome);
      Serial.println(F("] concluida!\n"));
      sincronizarBotao();
      return true;
    }
  }
  return false;
}

bool realizarGravacao3Segundos() {
  if (totalSinaisSalvos >= MAX_SINAIS) {
    Serial.println(F("\nERRO: Memoria temporaria cheia (26). Digite LIMPAR para gravar novos."));
    return false;
  }

  if (TEMPO_PREPARO_MS > 0) {
    Serial.println(F("\n[BOTAO 2] Posicione a mao na posicao inicial..."));
    delay(TEMPO_PREPARO_MS);
  }

  Serial.println(F("GRAVANDO (3.0s)... Faca o movimento exatamente na ordem desejada!"));

  unsigned long inicioGravacao = millis();

  for (uint8_t q = 0; q < NUM_QUADROS; q++) {
    unsigned long instanteAlvo = inicioGravacao + ((unsigned long)q * INTERVALO_QUADRO_MS);
    while (millis() < instanteAlvo) {}

    for (uint8_t i = 0; i < NUM_DEDOS; i++) {
      uint16_t leituraADC = lerPotMediaRapida(i);
      bancoDeSinais[totalSinaisSalvos].quadros[q][i] = converterPotParaAngulo(i, leituraADC);
    }

    if (q % 5 == 0) {
      Serial.print(F("."));
    }
  }

  while (millis() < inicioGravacao + ((unsigned long)NUM_QUADROS * INTERVALO_QUADRO_MS)) {}

  Serial.println(F("\nGravacao concluida!"));
  Serial.print(F("Inicio (0.0s): {"));
  for (uint8_t i = 0; i < NUM_DEDOS; i++) {
    Serial.print(bancoDeSinais[totalSinaisSalvos].quadros[0][i]);
    if (i < NUM_DEDOS - 1) Serial.print(F(", "));
  }
  Serial.print(F("} | Fim (3.0s): {"));
  for (uint8_t i = 0; i < NUM_DEDOS; i++) {
    Serial.print(bancoDeSinais[totalSinaisSalvos].quadros[NUM_QUADROS - 1][i]);
    if (i < NUM_DEDOS - 1) Serial.print(F(", "));
  }
  Serial.println(F("}"));

  return true;
}

void confirmarSalvamento(const char* nomeRecebido) {
  strncpy(bancoDeSinais[totalSinaisSalvos].nome, nomeRecebido, 9);
  bancoDeSinais[totalSinaisSalvos].nome[9] = '\0';

  Serial.print(F("SUCESSO! Movimento ["));
  Serial.print(bancoDeSinais[totalSinaisSalvos].nome);
  Serial.println(F("] salvo na RAM (50 quadros / 3.0s)."));
  Serial.println(F("Digite o nome dele para testar ou aperte o BOTAO para gravar outro.\n"));

  totalSinaisSalvos++;
}

void listarMovimentosSalvos() {
  Serial.println(F("\n=== LETRAS DEFINITIVAS (LOGICA PROPRIA) ==="));
  for (uint8_t l = 0; l < TOTAL_LETRAS_DEFINITIVAS; l++) {
    Serial.print(l + 1);
    Serial.print(F(". \""));
    Serial.print(LETRAS_DEFINITIVAS[l].nome);
    Serial.print(F("\" ("));
    Serial.print(LETRAS_DEFINITIVAS[l].numPassos);
    Serial.println(F(" passos)"));
  }

  Serial.println(F("\n=== MOVIMENTOS GRAVADOS NA RAM ==="));
  if (totalSinaisSalvos == 0) {
    Serial.println(F("Nenhum movimento temporario na RAM."));
  } else {
    for (uint8_t s = 0; s < totalSinaisSalvos; s++) {
      Serial.print(s + 1);
      Serial.print(F(". \""));
      Serial.print(bancoDeSinais[s].nome);
      Serial.print(F("\" | 0s: {"));
      for (uint8_t i = 0; i < NUM_DEDOS; i++) {
        Serial.print(bancoDeSinais[s].quadros[0][i]);
        if (i < NUM_DEDOS - 1) Serial.print(F(", "));
      }
      Serial.print(F("} -> 3s: {"));
      for (uint8_t i = 0; i < NUM_DEDOS; i++) {
        Serial.print(bancoDeSinais[s].quadros[NUM_QUADROS - 1][i]);
        if (i < NUM_DEDOS - 1) Serial.print(F(", "));
      }
      Serial.println(F("}"));
    }
  }
  Serial.println(F("========================================\n"));
}

void executarMovimentoExato(const char* nomeBusca) {
  if (executarLetraDefinitiva(nomeBusca)) {
    return;
  }

  for (uint8_t s = 0; s < totalSinaisSalvos; s++) {
    if (strcmp(bancoDeSinais[s].nome, nomeBusca) == 0) {
      Serial.print(F("Indo para a pose inicial de ["));
      Serial.print(bancoDeSinais[s].nome);
      Serial.println(F("]..."));

      aplicarPosePadrao(bancoDeSinais[s].quadros[0], ORDEM_PADRAO_ABRIR);
      delay(300);

      Serial.println(F("Reproduzindo os 3.0s exatos gravados pela luva..."));
      unsigned long inicioExecucao = millis();

      for (uint8_t q = 1; q < NUM_QUADROS; q++) {
        unsigned long instanteMeio = inicioExecucao + ((unsigned long)(q - 1) * INTERVALO_QUADRO_MS) + (INTERVALO_QUADRO_MS / 2);
        unsigned long instanteFim  = inicioExecucao + ((unsigned long)q * INTERVALO_QUADRO_MS);

        while (millis() < instanteMeio) {}
        for (uint8_t i = 0; i < NUM_DEDOS; i++) {
          uint8_t anterior = bancoDeSinais[s].quadros[q - 1][i];
          uint8_t alvo = bancoDeSinais[s].quadros[q][i];
          uint8_t meio = (uint8_t)(((int)anterior + (int)alvo) / 2);
          if (meio != anguloAtualServo[i]) {
            anguloAtualServo[i] = meio;
            servosDedos[i].write(meio);
          }
        }

        while (millis() < instanteFim) {}
        for (uint8_t i = 0; i < NUM_DEDOS; i++) {
          uint8_t alvo = bancoDeSinais[s].quadros[q][i];
          if (alvo != anguloAtualServo[i]) {
            anguloAtualServo[i] = alvo;
            servosDedos[i].write(alvo);
          }
        }
      }

      Serial.print(F("Movimento ["));
      Serial.print(bancoDeSinais[s].nome);
      Serial.println(F("] concluido!\n"));
      sincronizarBotao();
      return;
    }
  }

  Serial.print(F("Sinal \""));
  Serial.print(nomeBusca);
  Serial.println(F("\" nao encontrado. Digite LISTAR para ver os disponiveis."));
}

void setup() {
  Serial.begin(9600);
  pinMode(PINO_BOTAO, INPUT_PULLUP);

  for (uint8_t k = 0; k < NUM_DEDOS; k++) {
    uint8_t i = ORDEM_PADRAO_ABRIR[k];
    anguloAtualServo[i] = ANGULO_ABERTO[i];
    servosDedos[i].write(ANGULO_ABERTO[i]);
    servosDedos[i].attach(pinosServo[i]);
    delay(INTERVALO_SEQUENCIA_MS);
  }

  sincronizarBotao();

  Serial.println(F("=========================================================="));
  Serial.println(F(" PROTOTIPO LUVA LIBRAS - LOGICA PROPRIA POR LETRA (MEGA) "));
  Serial.println(F("=========================================================="));
  Serial.println(F("Digite uma LETRA DEFINITIVA (ex: ABERTA, FECHADA, L)"));
  Serial.println(F("ou aperte o BOTAO (Pino 2) para gravar novos testes."));
  Serial.println(F("Comandos: LISTAR | ABRIR | LIMPAR | <NOME DO SINAL>"));
  Serial.println(F("==========================================================\n"));
}

void loop() {
  unsigned long agora = millis();

  if (estadoAtual == MODO_ESPERA) {
    if (verificarCliqueBotao(agora)) {
      if (realizarGravacao3Segundos()) {
        limparBufferSerial();
        sincronizarBotao();
        estadoAtual = MODO_AGUARDANDO_NOME;
        Serial.println(F("\n>>> DIGITE O NOME DO MOVIMENTO (ou CANCELAR) e aperte ENTER:"));
      } else {
        sincronizarBotao();
      }
      return;
    }

    char comando[20];
    if (lerComandoSerial(comando, sizeof(comando), agora)) {
      if (strcmp(comando, "LISTAR") == 0) {
        listarMovimentosSalvos();
      } else if (strcmp(comando, "ABRIR") == 0) {
        Serial.println(F("Abrindo os 5 dedos..."));
        aplicarPosePadrao(ANGULO_ABERTO, ORDEM_PADRAO_ABRIR);
        Serial.println(F("Mao aberta.\n"));
        sincronizarBotao();
      } else if (strcmp(comando, "LIMPAR") == 0) {
        totalSinaisSalvos = 0;
        Serial.println(F("Memoria temporaria limpa!\n"));
      } else {
        executarMovimentoExato(comando);
      }
    }
  }
  else if (estadoAtual == MODO_AGUARDANDO_NOME) {
    char nomeDigitado[20];
    if (lerComandoSerial(nomeDigitado, sizeof(nomeDigitado), agora)) {
      if (strcmp(nomeDigitado, "CANCELAR") == 0) {
        Serial.println(F("Gravacao descartada.\n"));
      } else {
        confirmarSalvamento(nomeDigitado);
      }
      sincronizarBotao();
      estadoAtual = MODO_ESPERA;
    }
  }
}