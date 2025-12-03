# Como Publicar no GitHub

## Passo a Passo

### 1. Criar Repositório no GitHub

1. Acesse [GitHub](https://github.com) e faça login
2. Clique no botão **"+"** no canto superior direito → **"New repository"**
3. Preencha:
   - **Repository name**: `meu-jardim-arduino` (ou o nome que preferir)
   - **Description**: "Sistema de irrigação inteligente com ESP32 e Firebase"
   - **Visibility**: Escolha Public ou Private
   - ⚠️ **NÃO** marque "Initialize with README" (já temos um)
4. Clique em **"Create repository"**

### 2. Conectar Repositório Local ao GitHub

Execute os seguintes comandos no terminal (substitua `SEU_USUARIO` e `NOME_DO_REPO`):

```bash
cd /Users/eliezirmoreira/Documents/Arduino/meu-jardim

# Adicionar remote (substitua com sua URL do GitHub)
git remote add origin https://github.com/SEU_USUARIO/NOME_DO_REPO.git

# Ou se preferir SSH:
# git remote add origin git@github.com:SEU_USUARIO/NOME_DO_REPO.git

# Verificar remote
git remote -v

# Fazer push
git branch -M main
git push -u origin main
```

### 3. Verificar

Após o push, acesse seu repositório no GitHub e verifique que:
- ✅ Todos os arquivos estão lá
- ✅ `secrets.h` **NÃO** está no repositório (está no .gitignore)
- ✅ `secrets.h.example` está presente
- ✅ README.md está visível

## Estrutura de Segurança

O projeto está configurado para proteger suas credenciais:

- ✅ `secrets.h` está no `.gitignore` - **não será commitado**
- ✅ `secrets.h.example` é o template - **pode ser commitado**
- ✅ Usuários precisam copiar o exemplo e preencher com suas credenciais

## Próximos Passos

Após publicar, você pode:
- Adicionar badges ao README
- Criar releases/tags para versões
- Adicionar issues e pull requests
- Configurar GitHub Actions (se necessário)

