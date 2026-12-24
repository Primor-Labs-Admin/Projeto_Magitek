# MGAS-INT-04


## MGAS-INT-04 — áudio experimental

Checkpoint recuperado sem alteração funcional durante o empacotamento. Base: 72bbb109aa7966f2a51985fe5e64b212a294e63d. Regressão privada preservada: 626 passed in 113.79s (reports/MGAS-INT-04-pytest.txt); CI local sem ROM: 213 passed, 14 deselected; CTest 1/1. DSP/SPC700 LakeSnes adaptado do Rainbow Shell (MIT, angelo_wf e contribuidores), licença integral em native/vendor/lakesnes/LICENSE.LakeSnes.txt. IPL excluído. Geração PCM estéreo a 32 kHz nominal; comparação sintética de 4096 frames com DSP de referência e audição isolada de 63 instrumentos ROM/MGAS. Não inclui driver musical FFVI, áudio de batalha integrado, vitória ou retorno ao campo. Não é uma versão jogável nem runtime integralmente ROM-free. Evidências e script reproduzível em reports/MGAS-INT-04-*.txt, tests/test_mgas_audio.py e tools/mg04_dsp_reference.py. CI remoto deve ser verificado no commit publicado.
