<h1 align="center">🎬 CineDSi</h1>
<h3 align="center">Seu Jellyfin rodando no Nintendo DSi XL 🍿🎮</h3>

<p align="center">
<img src="https://img.shields.io/badge/Nintendo-DSi_XL-0aa?style=for-the-badge" alt="Nintendo DSi XL">
<img src="https://img.shields.io/badge/Video-24_FPS-2ea043?style=for-the-badge" alt="24 FPS">
<img src="https://img.shields.io/badge/Jellyfin-HTTPS-aa5cc3?style=for-the-badge" alt="Jellyfin por HTTPS">
<a href="../../releases/latest"><img src="https://img.shields.io/badge/Baixar-0.28.9-f88810?style=for-the-badge" alt="Baixar 0.28.9"></a>
</p>

<p align="center"><img src="assets/cinedsi-dsixl.gif" alt="CineDSi tocando um trecho de Resident Evil 5: Retribuição" width="560"></p>
<p align="center"><em>🧟 Um trecho de Resident Evil 5: Retribuição no CineDSi, gravado no emulador melonDS.</em></p>

> 🇺🇸 **English:** CineDSi is an unofficial Jellyfin client for the Nintendo DSi / DSi XL. Type your own server address on the console, then sign in with Quick Connect or username and password. The interface is in Portuguese.

## ✨ O que ele faz

- 📺 Filmes e séries do **seu** servidor Jellyfin, direto pelo Wi-Fi do DSi
- 🔐 Conexão HTTPS com verificação do certificado
- ⚡ Login por **Quick Connect** ou por **usuário e senha**
- 🌐 Servidor digitado no próprio DSi, sem precisar de PC
- 🧠 Memória RAM sempre cheia durante o filme, para não travar quando o Wi-Fi oscila
- 🔍 Modo Zoom para tirar as faixas pretas
- 🔊 Som reforçado e nivelado, com volume de 1x a 4x
- 💾 Filmes baixados no cartão SD, para assistir sem Wi-Fi
- 🖼️ Capas, busca, favoritos, legendas, escolha de áudio e continuar de onde parou

## 🆕 O que foi corrigido na 0.28.9

- 🧠 **A RAM não esvazia mais.** Antes, o app só baixava quando sobrava tempo entre os quadros. A RAM ia secando e o filme começava a atrasar.
- ⬇️ **Download com prioridade.** Agora ele baixa em pedaços pequenos o tempo todo, e quanto mais vazia a RAM, mais força ele dá para encher.
- ⚡ **HTTPS mais leve.** A parte que decifra o filme foi reescrita para gastar menos processador.
- ⏸️ **Pausa mais segura.** Durante a pausa ele continua baixando um pouquinho, por uns 7 minutos, para o servidor não derrubar a conexão.

| No emulador, depois de uns 40 s | 0.28.7 | 0.28.9 |
|---|---|---|
| 🧠 RAM guardada | 58 a 65 KB | cerca de 3.600 KB |
| 🐢 Atrasos | 4 a 20 | 0 |

💡 Durante o filme, o normal é a RAM ficar perto de **3.600 de 4.096**.

## 🚀 Como instalar

1. 📥 Baixe o `CineDSi.nds` em [**Releases**](../../releases/latest).
2. 💾 Copie para o cartão SD de um DSi desbloqueado, por exemplo na pasta `roms`.
3. ▶️ Abra pelo seu menu de homebrew, em **modo DSi**.

## 🌐 Como colocar o seu servidor

<p align="center"><img src="assets/telas.png" alt="Tela de entrada, teclado para digitar o servidor e código do Quick Connect"></p>

1. 📶 Conecte o Wi-Fi e escolha **Jellyfin online**.
2. ⌨️ Aperte **Y (Servidor)**, digite o endereço, como `meu.site.org` ou `meu.site.org:8920`, e toque em **Rtrn**.
3. 🔑 Entre de um destes jeitos:
   - ⚡ **A, Quick Connect:** aparece um código no DSi. No Jellyfin do celular ou do PC, abra seu perfil, toque em Quick Connect e digite o código.
   - 👤 **X, usuário e senha.**

💡 Se preferir usar o PC, crie o arquivo `CineDSi/servidor.txt` no cartão SD com o endereço na primeira linha.

### 📋 O servidor precisa ter

- 🔒 **HTTPS com certificado Let's Encrypt.** `http://`, endereço IP e certificado próprio não funcionam.
- 📍 Jellyfin na raiz do endereço. `site.org/jellyfin` ainda não funciona.
- 🎞️ Conversão de vídeo liberada para o usuário, porque é o servidor que prepara o filme para o DSi.
- 🕒 A data do DSi precisa estar certa, senão o certificado é recusado.

## 🎮 Durante o filme

| Botão na tela | O que faz |
|---|---|
| ⏪ `-30s` / `+30s` ⏩ | Volta ou avança 30 segundos |
| ⏯️ `PAUSA` | Pausa e continua |
| 🔍 `Tela` | Troca o modo de tela, com Zoom |
| 🔊 `Som` | Volume 1x, 2x, 3x ou 4x |
| 💡 `Brilho` | Brilho de 1 a 5 |

## 🧪 O que já foi testado

| Teste | Onde | Resultado |
|---|---|---|
| Vídeo, versão 0.28.6 | 🎮 DSi XL real | ✅ 24 FPS, nenhum quadro pulado |
| Vídeo do cartão, versão 0.28.8 | 💻 melonDS | ✅ 24 FPS, sem atrasos |
| Digitar servidor, HTTPS e código do Quick Connect, versão 0.28.8 | 💻 melonDS | ✅ Funcionou com o servidor de demonstração do Jellyfin |
| Filme pelo Wi-Fi, versão 0.28.9 | 🎮 DSi XL real | ✅ Não trava mais e a RAM não esvazia (teste feito na edição do autor, com o servidor já gravado) |
| Digitar o servidor no console, versão 0.28.9 | 🎮 DSi XL real | ⏳ Ainda não testado |

## 🛡️ Sua privacidade

- 🏠 A ROM não vem com nenhum servidor, usuário ou senha.
- 🎟️ O login salvo só é usado no servidor em que foi criado.
- ⚠️ Não compartilhe `cinedsi.ses` nem `CineDSi/wifi283.bin` do seu cartão: eles guardam seu login e suas redes Wi-Fi.

## 🧩 Código

A pasta [`src`](src) tem o núcleo escrito em C e assembly ARM: decodificador de vídeo, nivelador de som, zoom, escolha do servidor e o controle da RAM. O restante do aplicativo está só na ROM, então ela não pode ser recompilada a partir deste repositório.

## 📜 Avisos

Projeto de fã, sem ligação com Nintendo, Jellyfin, Capcom ou Sony Pictures. Nenhum filme acompanha o aplicativo: use somente conteúdo que você tem direito de assistir. O trecho do GIF pertence aos seus donos e serve só para demonstração.

<p align="center">Feito com 💙 para o DSi XL</p>
