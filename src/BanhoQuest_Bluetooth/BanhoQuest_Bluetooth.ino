// BanhoQuest - Projeto 3 / ODS 6
// Arduino Uno. Serial a 9600 baud: Monitor Serial ou modulo Bluetooth UART.
// 1-3 = perfil, S = status, P = placar, D = novo dia, T = modo de teste.

// --- Pinos do Arduino ---
const byte PINO_PIR = 2;
const byte PINO_BOTAO = 4;
const byte PINO_VERMELHO = 5;
const byte PINO_VERDE = 6;
const byte PINO_AZUL_RGB = 9;
const byte PINO_BUZZER = 8;
const byte PINO_LED_ECONOMIA = 10;
const byte PINO_TEMPERATURA = A0;
const byte PINO_VAZAO = A1;

// --- Calibracao e regras do jogo ---
const byte AMOSTRAS = 8;
const unsigned long INTERVALO_LEITURA = 50;
const unsigned long DEBOUNCE = 35;
const unsigned long JANELA_PRESENCA = 30000;
const unsigned long CONFIRMACAO = 300;
const unsigned long FIM_SEM_FLUXO = 1200;
const unsigned long META_TEMPO = 300000;
const unsigned long MINIMO_BANHO = 10000;
const float VAZAO_MAXIMA = 12.0;
const float META_VOLUME = 40.0;
const float TEMP_MINIMA = 32.0;
const float VAZAO_LIGAR = 0.8;
const float VAZAO_DESLIGAR = 0.4;
const byte FATOR_TESTE = 20;
const byte TOTAL_PERFIS = 3;
const byte META_DIAS = 5;
const byte BONUS_COLETIVO = 20;

// --- Estado dos perfis, sensores e sinalizacao ---
struct Perfil {
  unsigned long pontos;
  unsigned long pontosSemana;
  unsigned long recordeCentilitros;
  unsigned int ultimoDiaNaMeta;
  unsigned int sequencia;
  byte diasNaMetaSemana;
};

Perfil perfis[TOTAL_PERFIS] = {};
byte perfilAtual = 0;
unsigned int dia = 1;
bool bonusDaSemana = false;
bool modoTeste = false;

bool leituraBotao = HIGH;
bool botaoEstavel = HIGH;
unsigned long mudouBotao = 0;
unsigned long ultimaLeitura = 0;
unsigned long ultimaPresenca = 0;
bool detectouPresenca = false;
bool confirmando = false;
bool banhoAtivo = false;
unsigned long inicioBanho = 0;
unsigned long ultimoFluxo = 0;
unsigned long relatorioAnterior = 0;
bool alertouLimite = false;
float temperatura = 0;
float vazao = 0;
bool fluxoAtivo = false;
float litros = 0;

unsigned int piscadasRestantes = 0;
bool ledEconomiaAceso = false;
unsigned long ultimaPiscada = 0;
const unsigned int NOTAS_NIVEL[] = {523, 659, 784};
const byte TOTAL_NOTAS = sizeof(NOTAS_NIVEL) / sizeof(NOTAS_NIVEL[0]);
byte notaAtual = TOTAL_NOTAS;
unsigned long proximaNota = 0;

// --- RGB, LED de economia e buzzer ---
void corRGB(byte vermelho, byte verde, byte azul) {
  analogWrite(PINO_VERMELHO, vermelho);
  analogWrite(PINO_VERDE, verde);
  analogWrite(PINO_AZUL_RGB, azul);
}

void atualizarSinalizacao(unsigned long tempo) {
  if (tempo >= META_TEMPO) corRGB(255, 0, 0);
  else if (tempo >= META_TEMPO * 4 / 5) corRGB(255, 125, 0);
  else corRGB(0, 190, 0);
}

void atualizarRecompensas(unsigned long agora) {
  if (piscadasRestantes > 0 && agora - ultimaPiscada >= 180) {
    ultimaPiscada = agora;
    ledEconomiaAceso = !ledEconomiaAceso;
    digitalWrite(PINO_LED_ECONOMIA, ledEconomiaAceso);
    if (!ledEconomiaAceso) piscadasRestantes--;
  }

  if (notaAtual < TOTAL_NOTAS && agora - proximaNota < 0x80000000UL) {
    tone(PINO_BUZZER, NOTAS_NIVEL[notaAtual], 130);
    notaAtual++;
    proximaNota = agora + 170;
  }
}

// --- Niveis e placar semanal ---
byte nivel(unsigned long pontos) {
  if (pontos >= 240) return 3;
  if (pontos >= 120) return 2;
  if (pontos >= 40) return 1;
  return 0;
}

const __FlashStringHelper* nomeNivel(byte valor) {
  switch (valor) {
    case 1: return F("Riacho");
    case 2: return F("Rio");
    case 3: return F("Oceano");
    default: return F("Gota");
  }
}

void mostrarPlacar() {
  Serial.print(F("\n=== Placar da semana | dia "));
  Serial.print(dia);
  Serial.println(F(" ==="));
  byte ordem[TOTAL_PERFIS] = {0, 1, 2};
  for (byte i = 0; i < TOTAL_PERFIS; i++) {
    for (byte j = i + 1; j < TOTAL_PERFIS; j++) {
      if (perfis[ordem[j]].pontosSemana > perfis[ordem[i]].pontosSemana) {
        byte anterior = ordem[i];
        ordem[i] = ordem[j];
        ordem[j] = anterior;
      }
    }
    byte indice = ordem[i];
    const Perfil& perfil = perfis[indice];
    Serial.print(i + 1);
    Serial.print(F(". Perfil "));
    Serial.print(indice + 1);
    Serial.print(F(" | pontos: "));
    Serial.print(perfil.pontosSemana);
    Serial.print(F(" semana / "));
    Serial.print(perfil.pontos);
    Serial.print(F(" total | "));
    Serial.print(nomeNivel(nivel(perfil.pontos)));
    Serial.print(F(" | dias na meta: "));
    Serial.print(perfil.diasNaMetaSemana);
    Serial.print(F("/"));
    Serial.print(META_DIAS);
    Serial.print(F(" | recorde de economia: "));
    Serial.print(perfil.recordeCentilitros / 100.0, 2);
    Serial.println(F(" L"));
  }
}

void avancarDia() {
  dia++;
  if ((dia - 1) % 7 == 0) {
    bonusDaSemana = false;
    for (Perfil& perfil : perfis) {
      perfil.diasNaMetaSemana = 0;
      perfil.pontosSemana = 0;
    }
  }
  mostrarPlacar();
}

// --- Comandos pela Serial e troca de perfil ---
unsigned long tempoEmEscala(unsigned long decorrido) {
  return modoTeste ? decorrido * FATOR_TESTE : decorrido;
}

void selecionarPerfil(byte indice) {
  perfilAtual = indice;
  Serial.print(F("Perfil selecionado: "));
  Serial.println(perfilAtual + 1);
}

void mostrarEstado() {
  Serial.print(F("Perfil "));
  Serial.print(perfilAtual + 1);
  Serial.print(F(" | Estado: "));
  if (!banhoAtivo) {
    Serial.println(confirmando ? F("confirmando inicio") : F("aguardando banho"));
    return;
  }

  Serial.print(F("banho em andamento | Tempo: "));
  Serial.print(tempoEmEscala(ultimoFluxo - inicioBanho) / 1000.0, 1);
  Serial.print(F(" s | Temperatura: "));
  Serial.print(temperatura, 1);
  Serial.print(F(" C | Vazao: "));
  Serial.print(vazao, 1);
  Serial.print(F(" L/min | Volume: "));
  Serial.print(litros, 2);
  Serial.println(F(" L"));
}

void lerComandoSerial() {
  if (!Serial.available()) return;
  char comando = Serial.read();
  if (comando >= 'a' && comando <= 'z') comando -= 'a' - 'A';

  if (comando == 'P') {
    mostrarPlacar();
    return;
  }
  if (comando == 'S') {
    mostrarEstado();
    return;
  }
  if (comando >= '1' && comando < '1' + TOTAL_PERFIS) {
    if (banhoAtivo || confirmando) {
      Serial.println(F("Aguarde o fim da sessao para trocar de perfil."));
    } else {
      selecionarPerfil(comando - '1');
    }
    return;
  }

  if (comando != 'D' && comando != 'T') return;
  if (banhoAtivo || confirmando) {
    Serial.println(F("Aguarde o fim da sessao para alterar dia ou modo."));
  } else if (comando == 'D') {
    avancarDia();
  } else {
    modoTeste = !modoTeste;
    Serial.println(modoTeste ? F("Teste 20x: a meta de 5 min passa em 15 s.")
                              : F("Modo normal: tempo em escala real."));
  }
}

void lerBotao(unsigned long agora) {
  bool leitura = digitalRead(PINO_BOTAO);
  if (leitura != leituraBotao) {
    leituraBotao = leitura;
    mudouBotao = agora;
  }

  if (leitura == botaoEstavel || agora - mudouBotao < DEBOUNCE) return;
  botaoEstavel = leitura;
  if (leitura == HIGH || banhoAtivo || confirmando) return;

  selecionarPerfil((perfilAtual + 1) % TOTAL_PERFIS);
}

// --- Leitura dos sensores e inicio da sessao ---
float mediaAnalogica(byte pino) {
  unsigned int soma = 0;
  for (byte i = 0; i < AMOSTRAS; i++) soma += analogRead(pino);
  return soma / float(AMOSTRAS);
}

void lerSensores() {
  float tensao = mediaAnalogica(PINO_TEMPERATURA) * 5.0 / 1023.0;
  temperatura = (tensao - 0.5) * 100.0;
  vazao = mediaAnalogica(PINO_VAZAO) * VAZAO_MAXIMA / 1023.0;

  if (vazao >= VAZAO_LIGAR) fluxoAtivo = true;
  else if (vazao <= VAZAO_DESLIGAR) fluxoAtivo = false;
}

void confirmarInicio(unsigned long agora) {
  bool presencaRecente = detectouPresenca && agora - ultimaPresenca <= JANELA_PRESENCA;
  if (!presencaRecente || vazao < VAZAO_LIGAR || temperatura < TEMP_MINIMA) {
    confirmando = false;
    return;
  }
  if (!confirmando) {
    confirmando = true;
    inicioBanho = agora;
  }
  if (agora - inicioBanho < CONFIRMACAO) return;

  confirmando = false;
  banhoAtivo = true;
  ultimoFluxo = agora;
  litros = vazao * tempoEmEscala(agora - inicioBanho) / 60000.0;
  relatorioAnterior = 0;
  alertouLimite = false;
  piscadasRestantes = 0;
  ledEconomiaAceso = false;
  digitalWrite(PINO_LED_ECONOMIA, LOW);
  notaAtual = TOTAL_NOTAS;
  noTone(PINO_BUZZER);
  Serial.print(F("Banho iniciado | perfil "));
  Serial.println(perfilAtual + 1);
}

// --- Resultado do banho e desafio coletivo ---
void verificarBonusColetivo() {
  if (bonusDaSemana) return;
  for (const Perfil& perfil : perfis) {
    if (perfil.diasNaMetaSemana < META_DIAS) return;
  }
  bonusDaSemana = true;
  for (Perfil& perfil : perfis) {
    perfil.pontos += BONUS_COLETIVO;
    perfil.pontosSemana += BONUS_COLETIVO;
  }
  Serial.println(F("Desafio coletivo concluido! +20 pontos por perfil."));
}

void registrarResultado(unsigned long tempo, unsigned long agora) {
  Perfil& perfil = perfis[perfilAtual];
  byte niveisAnteriores[TOTAL_PERFIS];
  for (byte i = 0; i < TOTAL_PERFIS; i++) niveisAnteriores[i] = nivel(perfis[i].pontos);

  bool dentroDaMeta = tempo <= META_TEMPO && litros <= META_VOLUME;
  unsigned long pontosGanhos = 0;
  if (dentroDaMeta) {
    if (perfil.ultimoDiaNaMeta != dia) {
      bool diaConsecutivo = perfil.ultimoDiaNaMeta && perfil.ultimoDiaNaMeta + 1U == dia;
      perfil.sequencia = diaConsecutivo ? perfil.sequencia + 1U : 1U;
      perfil.ultimoDiaNaMeta = dia;
      perfil.diasNaMetaSemana++;
    }

    byte multiplicador = 1 + min(perfil.sequencia - 1U, 2U);
    pontosGanhos = (META_TEMPO - tempo) * 10UL / 60000UL * multiplicador;
    perfil.pontos += pontosGanhos;
    perfil.pontosSemana += pontosGanhos;

    float economia = META_VOLUME - litros;
    unsigned long centilitros = static_cast<unsigned long>(economia * 100.0 + 0.5);
    perfil.recordeCentilitros = max(centilitros, perfil.recordeCentilitros);
    piscadasRestantes = static_cast<unsigned int>(economia);
    ultimaPiscada = agora;
    verificarBonusColetivo();
  }

  Serial.print(F("Resultado: "));
  Serial.print(tempo / 1000.0, 1);
  Serial.print(F(" s | "));
  Serial.print(litros, 2);
  Serial.print(F(" L | "));
  Serial.print(dentroDaMeta ? F("dentro da meta") : F("fora da meta"));
  Serial.print(F(" | pontos do banho: "));
  Serial.print(pontosGanhos);
  if (dentroDaMeta) {
    Serial.print(F(" | sequencia: "));
    Serial.print(perfil.sequencia);
  }
  Serial.println();

  for (byte i = 0; i < TOTAL_PERFIS; i++) {
    byte nivelAtual = nivel(perfis[i].pontos);
    if (nivelAtual > niveisAnteriores[i]) {
      Serial.print(F("Perfil "));
      Serial.print(i + 1);
      Serial.print(F(" subiu para "));
      Serial.println(nomeNivel(nivelAtual));
      notaAtual = 0;
      proximaNota = agora;
    }
  }
  mostrarPlacar();
}

// --- Acompanhamento da sessao e encerramento por falta de vazao ---
void acompanharBanho(unsigned long agora, unsigned long intervalo) {
  if (fluxoAtivo) {
    ultimoFluxo = agora;
    litros += vazao * tempoEmEscala(intervalo) / 60000.0;
  }

  unsigned long tempo = tempoEmEscala(ultimoFluxo - inicioBanho);
  if (agora - ultimoFluxo >= FIM_SEM_FLUXO) {
    banhoAtivo = false;
    corRGB(0, 0, 55);
    if (tempo >= MINIMO_BANHO) registrarResultado(tempo, agora);
    else Serial.println(F("Leitura breve descartada (menos de 10 s de banho)."));
    Serial.println(F("Selecione o perfil e simule movimento e fluxo para outro banho."));
    return;
  }

  atualizarSinalizacao(tempo);
  if (!alertouLimite && tempo > META_TEMPO) {
    tone(PINO_BUZZER, 880, 420);
    alertouLimite = true;
    Serial.println(F("Limite de tempo ultrapassado."));
  }
  if (tempo - relatorioAnterior >= 15000UL) {
    relatorioAnterior = tempo;
    Serial.print(F("Tempo: "));
    Serial.print(tempo / 1000);
    Serial.print(F(" s | vazao: "));
    Serial.print(vazao, 1);
    Serial.print(F(" L/min | volume: "));
    Serial.print(litros, 2);
    Serial.println(F(" L"));
  }
}

// --- Inicializacao e ciclo principal ---
void setup() {
  const byte saidas[] = {
    PINO_VERMELHO, PINO_VERDE, PINO_AZUL_RGB, PINO_BUZZER, PINO_LED_ECONOMIA
  };
  pinMode(PINO_PIR, INPUT);
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  for (byte pino : saidas) pinMode(pino, OUTPUT);
  corRGB(0, 0, 55);
  Serial.begin(9600);
  Serial.println(F("BanhoQuest | ODS 6 | perfil 1 selecionado."));
  Serial.println(F("Botao troca perfil. Inicio: movimento, 32 C ou mais, e fluxo de agua detectado."));
  Serial.println(F("Comandos: 1-3 = perfil, S = status, P = placar, D = novo dia, T = teste 20x."));
}

void loop() {
  unsigned long agora = millis();
  if (digitalRead(PINO_PIR)) {
    detectouPresenca = true;
    ultimaPresenca = agora;
  }
  lerBotao(agora);
  lerComandoSerial();
  atualizarRecompensas(agora);

  unsigned long intervalo = agora - ultimaLeitura;
  if (intervalo < INTERVALO_LEITURA) return;
  ultimaLeitura = agora;
  lerSensores();

  if (banhoAtivo) acompanharBanho(agora, intervalo);
  else confirmarInicio(agora);
}
