# Wallpaper no capwm com feh

O capwm não desenha wallpaper sozinho. O `feh` faz isso: é leve e, depois de aplicar a imagem, fecha, sem ficar ocupando memória.

## 1. Instalar

| Distro | Comando |
|---|---|
| Fedora | `sudo dnf install feh` |
| Arch / CachyOS | `sudo pacman -S feh` |
| Debian / Ubuntu / Mint | `sudo apt install feh` |
| openSUSE | `sudo zypper install feh` |
| Void | `sudo xbps-install -S feh` |

## 2. Testar
Troque o caminho pelo da sua imagem:
```sh
feh --no-fehbg --bg-fill "$HOME/Imagens/wallpaper.jpg"
```

## 3. Aplicar em todo login
O capwm executa `~/.config/capwm/autostart.sh` ao iniciar. Abra o arquivo:
```sh
mkdir -p ~/.config/capwm
nano ~/.config/capwm/autostart.sh
```

Deixe uma única linha do `feh`, assim:
```sh
#!/bin/sh
feh --no-fehbg --bg-fill "$HOME/Imagens/wallpaper.jpg"
```

Salve e dê permissão de execução:
```sh
chmod +x ~/.config/capwm/autostart.sh
```

## Modos de exibição

| Opção | Resultado |
|---|---|
| `--bg-fill` | preenche a tela, cortando as sobras (recomendado) |
| `--bg-max` | mostra a imagem inteira, podendo deixar bordas |
| `--bg-scale` | estica até o tamanho da tela |
| `--bg-center` | centraliza no tamanho original |
| `--bg-tile` | repete a imagem lado a lado |

## Wallpaper aleatório
Sorteia uma imagem da pasta a cada login:
```sh
feh --no-fehbg --randomize --bg-fill "$HOME/Imagens/wallpapers/"
```

## Problemas comuns
- **`does not exist`:** o caminho ou o nome do arquivo está errado. Maiúsculas e minúsculas fazem diferença.
- **Não aparece no login:** confira o `chmod +x` e a primeira linha `#!/bin/sh`.
- **Fundo preto em uma versão antiga do capwm:** atualize o código, recompile com `make && sudo make install` e aperte Super+Shift+R.
