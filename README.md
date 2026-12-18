# 🚪 Abrir Tudo

**Libera os interiores do GTA VI: lugares da história, portas trancadas, armas em todo lugar e teleporte para 961 interiores.**

Addon do **[Buzzacaro Menu](https://github.com/Buzzacar0/buzzacaro-menu)** para GTA VI (Xbox 1.0.2.1 no PC). Feito pelo **Buzzacaro** para os vídeos do canal.

[![Baixar](https://img.shields.io/github/v/release/Buzzacar0/abrir-tudo?label=baixar&style=for-the-badge)](../../releases/latest)

> Não inclui nenhum arquivo do jogo. GTA VI é marca da Take-Two Interactive; este projeto não tem ligação com a Rockstar Games.

## O que faz

Port para C++ do [Open All Interiors](https://github.com/AvixWinner/open-all-interiors) de AvixWinner, feito para o Buzzacaro Menu:

- **Lugares da história**: tira a marca de "indisponível" de 733 lugares a cada 20 s (deixa de fora a prisão, o Dept. of Corrections, a casa do Jason e Watson Bay, como o original);
- **Destrancar portas** perto de você e as que você mira;
- **Armas em todo lugar**: tira o bloqueio de armas de clubes e lugares seguros;
- **Teleporte para 961 interiores**, separados por letra, e **Voltar** para onde você estava.

## Teclas e menu

Tudo pelo menu **F4 > Addons > Abrir Tudo**.

## Requisitos

- GTA VI no PC, build **Xbox 1.0.2.1**, rodando no [Vodka](https://github.com/skuza-oss/vodka)
- [ViceHook](https://github.com/0x000NULL/vicehook) (`ViceHook.dll` na pasta `mods`)
- **[Buzzacaro Menu](https://github.com/Buzzacar0/buzzacaro-menu)** (o `Kerosene.asi` na pasta `mods`): o addon aparece dentro dele

## Instalação

1. Baixe o zip em [Releases](../../releases/latest).
2. Copie `AbrirTudo.asi` para a pasta `mods` do jogo, ao lado do `Kerosene.asi` (Buzzacaro Menu).
3. Abra o jogo (ou aperte **Insert** com ele aberto para recarregar). No jogo: **F4 > Addons**.


## Compilar

Precisa do Visual Studio 2022 (ou Build Tools) com **Desenvolvimento para desktop com C++**. Dê dois cliques em `build.bat`: sai `AbrirTudo.asi` na mesma pasta. O SDK do ViceHook já vem em `vicehook/`.

## Créditos

- [Open All Interiors](https://github.com/AvixWinner/open-all-interiors), de AvixWinner (**GPL-3.0-or-later**): a lógica e a lista de lugares (`dados.h`). Por isso este repositório inteiro é **GPL-3.0-or-later** (veja `LICENSE`).
- [ViceHook](https://github.com/0x000NULL/vicehook), de Ethan Aldrich (MIT): o SDK em `vicehook/` mantém a licença e o aviso dele; os nomes dos natives vêm do NativeDB do [ScriptHook VI](https://github.com/modpapi/scripthook-vi) (CC BY 4.0, `vicehook/LICENSE-nativedb`).
- [Kerosene](https://github.com/ACDevkit/Kerosene), de ACDevkit e colaboradores (MIT): a API de addons (`kerosene_addon.h`, `LICENSE-Kerosene.txt`), base do Buzzacaro Menu.

## Licença

GPL-3.0-or-later (por ser port do Open All Interiors). Veja `LICENSE`.
