#!/bin/bash
# Mantém o daemon do jogo vivo; se ele cair, religa do último ponto em disco.
. "$HOME/magitek/ff6/ambiente.sh"; cd "$HOME/magitek/ff6"
e_apd(){ [ -n "$1" ] && tr '\0' ' ' < "/proc/$1/cmdline" 2>/dev/null | grep -q 'autoplay/apd.py'; }
while true; do
  if ! e_apd "$(cat run/vivo.pid 2>/dev/null)"; then
    for f in run/ck/*.pid; do [ -e "$f" ] || continue; p=$(cat "$f"); e_apd "$p" && kill -9 "$p"; rm -f "$f"; done
    rm -f run/ck/*.wake run/vivo.pid
    echo "$(date '+%F %T') ligando do ponto $(cat run/pontos/ultimo)"
    python3 "$AP/apd.py" --ponto >> run/apd.log 2>&1 &
    sleep 8
    for r in rotinas rotinas_roteiro rotinas_pc; do [ -e "$AP/$r.py" ] && timeout 60 "$AP/ap" "$AP/$r.py"; done
  fi
  sleep 10
done
