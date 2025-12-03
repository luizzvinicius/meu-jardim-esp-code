# Sistema de Irrigação - Documentação Técnica

## Estrutura Modular

O sistema foi desenvolvido de forma modular para facilitar manutenção e expansão:

### Módulos Criados

#### 1. **config.h / config.cpp** - Gerenciamento de Configuração
- Armazena configurações na EEPROM para persistência após desligamento
- Estrutura `IrrigationConfig` contém:
  - Horário de agendamento (HH:MM)
  - Dias da semana habilitados
  - Limite de umidade
  - Duração das zonas (MM:SS)
  - Timestamps de shutdown das zonas (para recuperação após reinicialização)

#### 2. **firebase_config.h / firebase_config.cpp** - Leitor de Configuração Firebase
- Busca configurações do Firebase Realtime Database (carregamento inicial)
- Lê:
  - `/config/agendamento/time` - Horário de irrigação
  - `/config/agendamento/weekDays` - Array de dias da semana
  - `/config/umidade_limite` - Limite de umidade
  - `/config/zonas/zona1` - Duração zona 1 (MM:SS)
  - `/config/zonas/zona2` - Duração zona 2 (MM:SS)

#### 2.1. **firebase_realtime.h / firebase_realtime.cpp** - Listeners em Tempo Real ⭐ NOVO
- Estabelece streams em tempo real do Firebase Realtime Database
- Monitora mudanças instantâneas em:
  - `/config/agendamento` - Atualiza horário e dias quando alterados
  - `/config/umidade_limite` - Atualiza limite quando alterado
  - `/config/zonas` - Atualiza durações das zonas quando alteradas
- Reconexão automática em caso de timeout ou erro
- Salva automaticamente na EEPROM quando recebe atualizações

#### 3. **relay.h / relay.cpp** - Controle de Relés
- Controla os relés das zonas
- Pinos definidos:
  - `RELAY_ZONE1_PIN` = 25
  - `RELAY_ZONE2_PIN` = 26
- Funções: ligar/desligar zonas individualmente ou todas

#### 4. **irrigation.h / irrigation.cpp** - Agendador de Irrigação
- Verifica se é hora de irrigar (dia + horário)
- Inicia irrigação quando condições são atendidas
- Calcula tempos de shutdown baseado nas durações das zonas
- Monitora e desliga zonas no momento correto
- Persiste tempos de shutdown na EEPROM

## Fluxo de Funcionamento

### Inicialização (setup)
1. Inicializa EEPROM e carrega configuração salva
2. Verifica se há zonas ativas (após reinicialização por falta de energia)
3. Conecta Wi-Fi
4. Sincroniza horário NTP
5. Conecta Firebase
6. Busca configurações atualizadas do Firebase (carregamento inicial)
7. Salva novas configurações na EEPROM
8. **Inicia streams em tempo real** para receber atualizações instantâneas

### Loop Principal
1. **Processamento de Streams Firebase** (a cada loop):
   - Processa atualizações recebidas via streams em tempo real
   - Atualiza configuração local quando valores mudam no Firebase
   - Salva automaticamente na EEPROM
   - Reconecta streams em caso de erro ou timeout

2. **Scheduler de Irrigação** (a cada 10 segundos):
   - Verifica se é dia agendado
   - Verifica se é horário agendado
   - Se sim, inicia irrigação:
     - Liga ambas as zonas
     - Calcula tempos de shutdown
     - Salva na EEPROM

3. **Monitoramento de Shutdown** (a cada 1 segundo quando irrigando):
   - Verifica se chegou a hora de desligar cada zona
   - Desliga zona quando tempo expira
   - Quando ambas desligam, finaliza irrigação

4. **Sensor de Umidade** (a cada 5 segundos):
   - Lê sensor analógico
   - Calcula porcentagem
   - Envia para Firebase

## Recuperação Após Falta de Energia

O sistema é resiliente a quedas de energia:

1. **Tempos de Shutdown na EEPROM**: Quando irrigação inicia, os timestamps de shutdown são salvos
2. **Verificação no Startup**: Ao reiniciar, verifica se há zonas que deveriam estar ativas
3. **Recuperação Inteligente**:
   - Se tempo de shutdown já passou → desliga zona
   - Se tempo ainda não chegou → mantém zona ligada e continua monitorando

## Formato de Dados Firebase

```json
{
  "config": {
    "agendamento": {
      "time": "04:00",           // HH:MM formato 24h
      "weekDays": ["Terça", "Domingo", "Quarta"]  // Nomes em português
    },
    "umidade_limite": 20,        // 0-100
    "zonas": {
      "zona1": "04:04",          // MM:SS (4 minutos e 4 segundos)
      "zona2": "06:00"           // MM:SS (6 minutos)
    }
  }
}
```

## Mapeamento de Dias da Semana

- **Segunda** = índice 0
- **Terça** = índice 1
- **Quarta** = índice 2
- **Quinta** = índice 3
- **Sexta** = índice 4
- **Sábado** = índice 5
- **Domingo** = índice 6

## Configuração de Pinos

Ajuste os pinos dos relés em `relay.h`:
```cpp
#define RELAY_ZONE1_PIN 25
#define RELAY_ZONE2_PIN 26
```

## Funcionalidades Implementadas ✅

1. **✅ Notificações Firebase em Tempo Real**: 
   - Listeners implementados via `firebase_realtime.h/cpp`
   - Quando usuário altera config no app, ESP32 recebe atualização instantaneamente
   - Atualiza EEPROM automaticamente
   - Reconexão automática em caso de falha

## Próximos Passos (Futuro)

1. **Irrigação por Umidade**: Usar `umidade_limite` para ativar irrigação automática quando umidade estiver baixa

2. **Logs de Irrigação**: Registrar histórico de irrigações no Firebase

3. **Controle Manual Remoto**: Adicionar path para ativar/desativar irrigação manualmente via app

## Compilação

Certifique-se de ter as seguintes bibliotecas instaladas:
- `Firebase ESP Client` (via Library Manager)
- `EEPROM` (incluída no ESP32)

## Debug

O sistema imprime logs detalhados no Serial Monitor (115200 baud):
- ✅ Sucesso
- ⚠️ Aviso
- ❌ Erro
- 📋 Configuração
- 🔵 Zona 1
- 🟢 Zona 2
- 🚰 Irrigação
- 💧 Umidade



