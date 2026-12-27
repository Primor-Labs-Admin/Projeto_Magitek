# A pasta do projeto é achada pelo lugar deste arquivo (funciona fora de ~/magitek); MAGITEK pode forçar outra.
MAGITEK="${MAGITEK:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"; export MAGITEK
export AP_NUCLEO=$MAGITEK/ff6/nucleo2 AP_RUN=$MAGITEK/ff6/run
export AP_ROM=$MAGITEK/ff6/rom/ff3_usa_1.0.sfc AP_ESTADOS=$MAGITEK/ff6/estados
export AP=$MAGITEK/repo/tools/autoplay
