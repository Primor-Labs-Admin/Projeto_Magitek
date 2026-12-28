#!/bin/bash
# liga.sh [PONTO]: liga o daemon do jogo em segundo plano a partir do ponto (padrao: o ultimo) e carrega as rotinas. Sem servico.
. "$(dirname "${BASH_SOURCE[0]}")/../../../ff6/ambiente.sh"; cd "$MAGITEK/ff6"
p=$(cat run/vivo.pid 2>/dev/null)
if [ -n "$p" ] && tr '\0' ' ' < "/proc/$p/cmdline" 2>/dev/null | grep -q 'autoplay/apd.py'; then echo "ja ligado ($p)"; exit 1; fi
rm -f run/ck/*.wake run/ck/*.pid run/vivo.pid
nice nohup python3 "$AP/apd.py" --ponto "${1:-$(cat run/pontos/ultimo)}" >> run/apd.log 2>&1 < /dev/null &
for i in $(seq 60); do [ -s run/vivo.pid ] && break; sleep 0.5; done
for r in rotinas rotinas_roteiro rotinas_pc; do "$AP/ap" "$AP/$r.py"; done
