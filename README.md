# Meu Jardim - Sistema de Irrigação Inteligente ESP32

Sistema de irrigação automatizado com ESP32 que se conecta ao Firebase Realtime Database para controle remoto e monitoramento em tempo real.

## 🌟 Características

- ✅ **Irrigação Automatizada**: Agendamento por horário e dias da semana
- ✅ **Sincronização em Tempo Real**: Atualizações instantâneas do Firebase
- ✅ **Persistência de Dados**: Configurações salvas na EEPROM
- ✅ **Recuperação Inteligente**: Continua irrigação após reinicialização
- ✅ **Monitoramento de Umidade**: Sensor de umidade do solo integrado
- ✅ **Controle de Múltiplas Zonas**: Suporte para 2 zonas independentes

## 📋 Requisitos

### Hardware
- ESP32 (qualquer variante)
- 2 Relés para controle das zonas de irrigação
- Sensor de umidade do solo (analógico)
- Fonte de alimentação adequada

### Software
- Arduino IDE ou PlatformIO
- Bibliotecas necessárias:
  - `Firebase ESP Client` (via Library Manager)
  - `EEPROM` (incluída no ESP32)

## 🚀 Instalação

1. **Clone o repositório** ou baixe os arquivos do projeto

2. **Instale as bibliotecas**:
   - Abra o Arduino IDE
   - Vá em `Sketch` → `Include Library` → `Manage Libraries`
   - Procure e instale: `Firebase ESP Client`

3. **Configure as credenciais**:
   - Copie o arquivo de exemplo:
     ```bash
     cp secrets.h.example secrets.h
     ```
   - Edite `secrets.h` e preencha com suas credenciais:
     ```cpp
     #define WIFI_SSID "Seu_WiFi"
     #define WIFI_PASSWORD "Sua_Senha"
     #define API_KEY "Sua_API_Key"
     #define DATABASE_URL "https://seu-projeto.firebaseio.com/"
     ```
   - ⚠️ **Importante**: O arquivo `secrets.h` está no `.gitignore` e não será commitado. Isso mantém suas credenciais seguras.

4. **Configure os pinos** (se necessário):
   - Edite `relay.h` para ajustar os pinos dos relés
   - Edite `meu-jardim.ino` para ajustar o pino do sensor

5. **Faça o upload** para o ESP32

## ⚙️ Configuração

### Estrutura do Firebase Realtime Database

O sistema espera a seguinte estrutura no Firebase:

```json
{
  "config": {
    "agendamento": {
      "time": "07:00",
      "weekDays": {
        "Segunda": true,
        "Terça": false,
        "Quarta": true,
        "Quinta": false,
        "Sexta": true,
        "Sábado": false,
        "Domingo": true
      }
    },
    "umidade_limite": 40,
    "zonas": {
      "zona1": "15:00",
      "zona2": "20:00"
    }
  },
  "sensores": {
    "umidade_solo": {
      "value": 65,
      "updatedAt": "2024-01-15T10:30:00Z"
    }
  }
}
```

### Formato dos Dados

- **Horário de Agendamento**: Formato `HH:MM` (24 horas)
- **Dias da Semana**: Nomes em português (Segunda, Terça, Quarta, Quinta, Sexta, Sábado, Domingo)
- **Limite de Umidade**: Valor entre 0-100 (porcentagem)
- **Duração das Zonas**: Formato `MM:SS` (minutos:segundos)

## 🔄 Sincronização em Tempo Real

O sistema implementa **listeners em tempo real** do Firebase Realtime Database. Isso significa que:

- ✅ **Atualizações Instantâneas**: Quando você altera uma configuração no app, o ESP32 recebe a atualização imediatamente
- ✅ **Sem Polling**: Não é necessário fazer requisições periódicas - o Firebase envia as mudanças automaticamente
- ✅ **Reconexão Automática**: Se a conexão cair, o sistema reconecta automaticamente

### Paths Monitorados

O sistema monitora em tempo real os seguintes paths:

- `/config/agendamento` - Horário e dias da semana
- `/config/umidade_limite` - Limite de umidade do solo
- `/config/zonas` - Durações das zonas de irrigação

### Como Funciona

1. **Inicialização**: O sistema carrega a configuração inicial do Firebase
2. **Streams**: Estabelece conexões de stream para cada path configurado
3. **Atualizações**: Quando um valor muda no Firebase:
   - O ESP32 recebe a notificação via stream
   - Atualiza a configuração local
   - Salva na EEPROM para persistência
   - Aplica a mudança imediatamente

## 📡 Monitoramento

### Sensor de Umidade

O sistema lê o sensor de umidade a cada 5 segundos e envia os dados para:
- Firebase: `/sensores/umidade_solo`

### Logs no Serial Monitor

Configure o Serial Monitor para **115200 baud** para ver os logs:

- ✅ Sucesso
- ⚠️ Aviso
- ❌ Erro
- 📥 Atualização recebida do Firebase
- 💾 Configuração salva
- 🌱 Status das zonas
- 💧 Leitura de umidade

## 🏗️ Arquitetura

O projeto é modular e organizado em componentes:

### Módulos Principais

1. **config.h/cpp** - Gerenciamento de configuração e EEPROM
2. **firebase_config.h/cpp** - Leitor inicial de configuração do Firebase
3. **firebase_realtime.h/cpp** - **NOVO**: Listeners em tempo real do Firebase
4. **relay.h/cpp** - Controle dos relés das zonas
5. **irrigation.h/cpp** - Agendador e lógica de irrigação

### Fluxo de Funcionamento

```
Inicialização
    ↓
Carrega EEPROM
    ↓
Conecta Wi-Fi
    ↓
Sincroniza NTP
    ↓
Conecta Firebase
    ↓
Carrega Config Inicial
    ↓
Inicia Streams em Tempo Real
    ↓
Loop Principal:
    ├─ Processa Streams (atualizações Firebase)
    ├─ Verifica Agendamento
    ├─ Monitora Irrigação
    └─ Lê Sensor de Umidade
```

## 🔧 Configuração de Pinos

### Pinos Padrão

- **Sensor de Umidade**: GPIO 33
- **Relé Zona 1**: GPIO 25
- **Relé Zona 2**: GPIO 26

Para alterar, edite os arquivos correspondentes:
- `meu-jardim.ino` - Pino do sensor
- `relay.h` - Pinos dos relés

## 📚 Documentação Adicional

Para informações técnicas detalhadas sobre o sistema de irrigação, consulte:
- [README_IRRIGATION.md](./README_IRRIGATION.md) - Documentação técnica completa

## 🐛 Troubleshooting

### Streams não conectam
- Verifique se o Firebase está configurado corretamente
- Confirme que as credenciais (API_KEY e DATABASE_URL) estão corretas
- Verifique a conexão Wi-Fi

### Atualizações não chegam
- Verifique os logs no Serial Monitor
- Confirme que os paths no Firebase estão corretos
- Verifique se há erros de conexão

### Sensor não funciona
- Verifique a conexão do sensor no pino correto
- Ajuste `VALOR_SECO` e `VALOR_MOLHADO` conforme seu sensor

## 🔐 Segurança

⚠️ **Importante**: 
- Não commite credenciais no repositório
- Use variáveis de ambiente ou arquivos de configuração separados
- Configure as regras de segurança do Firebase adequadamente

## 📝 Licença

Este projeto é parte do sistema Meu Jardim.

## 🤝 Contribuindo

Sugestões e melhorias são bem-vindas!

---

**Desenvolvido com ❤️ para automação de irrigação**

