#!/bin/bash
# Abre turnos seguidos do Claude no OpenCode até existir ff6/FIM. Turno que falha espera antes de repetir.
# Usa o servidor normal do OpenCode (um só executor). Antes de cada turno interrompe só sessões "FF6 autoplay"
# que o servidor tenha retomado sozinho, para nunca haver dois jogando.
export PATH="$HOME/.local/bin:/usr/local/bin:/usr/bin:/bin"
cd "$HOME/magitek"
interrompe(){
  for s in $(timeout 20 opencode api GET /api/session/active 2>/dev/null | jq -r '.data|keys[]'); do
    t=$(timeout 20 opencode api GET "/api/session/$s" 2>/dev/null | jq -r '.data.title // .title // empty')
    case "$t" in "FF6 autoplay"*) echo "$(date '+%F %T') interrompendo $s ($t)"; timeout 20 opencode api POST "/api/session/$s/interrupt" >/dev/null 2>&1;; esac
  done
}
servidor(){ timeout 20 opencode service status 2>/dev/null | grep -qi 'running\|http' || { systemd-run --user --scope -q opencode service start; sleep 8; }; }
if [ "$1" = --interrompe ]; then interrompe; exit 0; fi
espera=60; mkdir -p ff6/turnos
while [ ! -e ff6/FIM ]; do
  servidor; interrompe; sleep 3
  l=ff6/turnos/$(date +%Y%m%d-%H%M%S).log; i=$(date +%s)
  timeout -k 30 4h opencode run -m claude-agent/opus --auto --title "FF6 autoplay $(date '+%d/%m %H:%M')" \
    "Leia TAREFA.md e DIARIO.md nesta pasta e continue jogando a partir do ponto atual. Não pare nem pergunte; siga o máximo que puder neste turno." > "$l" 2>&1 < /dev/null
  c=$?; d=$(( $(date +%s) - i )); echo "$(date '+%F %T') turno terminou: código $c, ${d}s, $l"
  if [ $c -ne 0 ] && [ $c -ne 124 ] || [ $d -lt 120 ]; then sleep $espera; espera=$(( espera*2 > 1800 ? 1800 : espera*2 )); else espera=60; sleep 5; fi
done
