# BanhoQuest

O BanhoQuest é um protótipo com Arduino Uno que acompanha o tempo e o volume estimado de um banho e transforma o resultado em pontos, níveis e desafios semanais. O projeto foi desenvolvido no Trabalho Final (P4) de Trabalho Interdisciplinar I: Programação, no curso de Ciência da Computação da PUC Minas, campus Lourdes. A proposta se relaciona ao **ODS 6 (Água potável e saneamento)**, em especial ao uso eficiente da água.

**Equipe:** Esther Dantas, Henrique Azevedo e Henrique Otavio.

## Como funciona

O botão seleciona um dos três perfis. O sensor PIR detecta movimento, o TMP36 mede a temperatura e o potenciômetro representa a vazão no protótipo. O Arduino calcula a média de oito leituras de cada entrada analógica e converte os valores em temperatura e vazão simulada. O fluxo é reconhecido a partir de 0,8 L/min e tratado como encerrado a 0,4 L/min ou menos.

1. O banho começa após 300 ms com movimento recente, temperatura de pelo menos 32 °C e vazão de pelo menos 0,8 L/min.
2. Durante a sessão, o Arduino estima o volume pela vazão e pelo tempo. O LED RGB sinaliza verde até 4 min, amarelo a partir de 4 min e vermelho a partir de 5 min. O buzzer toca ao ultrapassar 5 min.
3. O banho termina após 1,2 s sem fluxo. Sessões com menos de 10 s na escala do jogo são descartadas. O firmware informa o resultado e atualiza o placar pela serial.

### Pontos e recompensas

- A meta é concluir o banho em até **5 min** e usar até **40 L estimados**. Dentro das duas metas, o jogo calcula pontos a partir de 10 pontos por minuto poupado, truncando o valor antes de aplicar o multiplicador. Fora da meta, a sessão rende zero pontos.
- O multiplicador sobe de 1× para 2× e 3× conforme a sequência de dias consecutivos na meta. O LED azul pisca uma vez por litro inteiro abaixo do limite de 40 L em um banho dentro da meta.
- Os níveis são Gota (0 pontos), Riacho (40), Rio (120) e Oceano (240). O buzzer toca uma melodia quando um perfil sobe de nível.
- O placar ordena os perfis pelos pontos da semana. Quando cada perfil completa cinco dias na meta na mesma semana, todos recebem 20 pontos. O avanço de dias é manual na demonstração e o placar fica em memória durante a execução.

## Circuito e código

![Montagem simulada do BanhoQuest no Tinkercad](docs/imagens/circuito_tinkercad.png)

| Pinos | Componente | Uso |
| --- | --- | --- |
| A0 | TMP36 | Temperatura |
| A1 | Potenciômetro | Simulação da vazão de 0 a 12 L/min |
| D2 | Sensor PIR | Detecção de movimento |
| D4 | Botão com `INPUT_PULLUP` | Troca de perfil |
| D5, D6 e D9 | LED RGB de cátodo comum | Sinalização em PWM |
| D8 | Buzzer piezoelétrico | Alerta e melodia |
| D10 | LED azul | Recompensa por economia estimada |
| D0/RX e D1/TX | UART do Arduino | Interface serial para a integração física com Bluetooth |

1. Abra o [firmware BanhoQuest_Bluetooth.ino](src/BanhoQuest_Bluetooth/BanhoQuest_Bluetooth.ino) na Arduino IDE e selecione a placa Arduino Uno.
2. Na simulação, use o Monitor Serial a **9600 baud**. Para a demonstração no celular, a mesma serial é acessada por um módulo Bluetooth compatível com o Arduino e com o aplicativo do celular. A figura mostra a montagem simulada.
3. Selecione um perfil. Simule movimento no PIR, ajuste a temperatura a pelo menos 32 °C e aumente a vazão no potenciômetro. Ao zerar a vazão, confira duração, volume estimado, pontos e placar.

| Comando | Ação |
| --- | --- |
| `1`, `2`, `3` | Seleciona o perfil |
| `S` | Consulta o status |
| `P` | Exibe o placar |
| `D` | Avança um dia do jogo |
| `T` | Liga ou desliga o modo de teste 20×. Nesse modo, 15 s correspondem à meta de 5 min |

Durante o início ou o andamento de um banho, `S` e `P` continuam disponíveis. A troca de perfil, de dia e de modo volta a ficar disponível ao fim da sessão.

## Documentação

- [Relatório técnico](docs/Relatorio_Tecnico_BanhoQuest_P4.pdf)
- [Algoritmo em pseudocódigo](docs/Algoritmo_Pseudocodigo_BanhoQuest.pdf)
- [Proposta de produto (MVP)](docs/Proposta_de_Produto_MVP_BanhoQuest.pdf)
- [Montagem simulada no Tinkercad](docs/imagens/circuito_tinkercad.png)

## Pendências da entrega

- [ ] Exportar os slides finais em PDF e incluí-los em `docs/`.
- [ ] Inserir o link do vídeo final do pitch de até 3 min.
- [ ] Incluir fotos do protótipo físico e atualizar a documentação do circuito com o módulo Bluetooth usado na bancada.
- [ ] Validar a montagem física, conferir a leitura dos sensores e testar o envio de comandos e o recebimento do placar no celular. Demonstrar esse funcionamento ao vivo.
- [ ] Incluir o link do vídeo da demonstração para concorrer ao prêmio do período.

O potenciômetro representa a vazão no circuito da figura. Medir a vazão em um banho real exigiria um sensor de vazão e calibração própria. Os testes feitos em simulação e em ambiente local estão descritos no relatório.
