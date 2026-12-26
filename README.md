# capwm

**Made by Claude**, Anthropic's AI. **Published by** felipedavevavitor-collab.

![Captura de tela do capwm](captura.png)

![capwm com janelas em mosaico](captura2.png)

Um window manager pequeno, em mosaico, com atalhos do i3. Feito em C com Xlib e Xft (X11).

**Feito com o Claude**, a IA da Anthropic.

> ⚠️ **Projeto indie e experimental.** Não tem intenção de lucro nem a expectativa de ser usado por alguém no dia a dia. Ele só funciona. **Não há nenhuma garantia:** pode quebrar, travar a sessão ou não rodar na sua máquina. Use por sua conta e risco.

## O que ele tem
- Mosaico: principal + pilha, linhas ou uma janela por vez
- Barra superior com botão Apps, 9 áreas de trabalho, título e relógio
- Janelas flutuantes e tela cheia
- Sem animações e sem compositor
- Uns 8 a 12 MB de RAM (só o WM, medido em uso leve)

## Inspiração
O código não é um fork. As referências de design são:
- **i3wm:** atalhos e uso por teclado
- **GNOME:** barra no topo e cor de destaque
- **dwm:** modelo parecido de mosaico e configuração em `config.h`

## Instalação
```sh
git clone https://github.com/felipedavevavitor-collab/Capwm-Linux-Indie-WM
cd Capwm-Linux-Indie-WM
chmod +x instalar-capwm.sh
./instalar-capwm.sh
```

O window manager também roda no Fedora 45 (instalação feita pelo método manual).

O instalador:
1. pergunta a família da sua distro e a tela de login que você usa;
2. instala as dependências;
3. copia o código para `~/.local/share/capwm` e compila;
4. registra a sessão em `/usr/share/xsessions`;
5. se você pedir, troca o login para o LightDM.

Depois, reinicie e escolha a sessão **capwm** na tela de login.

Famílias previstas: Fedora, Arch, Debian/Ubuntu, openSUSE e Void. O instalador único foi testado só no Ubuntu, até a compilação e instalação. Distros imutáveis não são suportadas.

## Atalhos (Super = tecla Win)
| Atalho | Ação |
|---|---|
| Super+Enter | terminal |
| Super+R | rofi |
| Super+Shift+Q | fechar janela |
| Super+setas | mudar o foco |
| Super+Shift+setas | mover janela |
| Super+Ctrl+esquerda/direita | redimensionar a principal |
| Super+H / V / W | lado a lado / empilhado / uma por vez |
| Super+F | tela cheia |
| Super+Shift+Espaço | flutuar |
| Super+1..9 | trocar de área |
| Super+Shift+1..9 | enviar janela para a área |
| Super+Shift+R / E | reiniciar o WM / sair |

## Configuração
Edite `~/.local/share/capwm/config.h` e rode nessa pasta:
```sh
make && sudo make install
```
Depois aperte Super+Shift+R. Wallpaper e programas de início ficam em `~/.config/capwm/autostart.sh`.

Rodar o instalador de novo recria o `config.h`. A pasta anterior fica salva como cópia `.bak`.

## Desinstalar
```sh
cd ~/.local/share/capwm && sudo make uninstall
```

## Limitações
Sem bandeja, notificações, bloqueio de tela ou indicadores de rede e bateria. Pensado para um monitor só.
