; Evolucao dos espers: codigo do mod (65C816, ca65). Quem monta e tools/mods/evolucao_espers.py; formato em docs/MODS.md.
;
; - Personagem: vigor, velocidade, resistencia e magia saem do valor inicial da ROM mais um crescimento por nivel. A ficha
;   guardada no save nao e tocada: desligar o mod traz de volta os numeros antigos.
; - Esper: junta os pontos de magia de cada luta (ate 100) e vai do nivel 1 ao 5 (Mestre). As casas da arvore valem so
;   para quem esta com ele equipado.
;
; Memoria, na parte que o jogo salva e nao usa:
;   7E:1E1D  27 bytes  pontos de cada esper, 0 a 100
;   7E:1E38   8 bytes  rascunho
;   7E:1E70  12 bytes  escolhas: 3 niveis (2, 3 e 4) x 32 bits; bit ligado = segunda casa
;   7E:1E7C   3 bytes  marca; sem ela, tudo acima e zerado
.p816
.smart off

PONTOS   = $1E1D
NIVEL    = $1E38        ; 0 a 4
ESCOLHAS = $1E39        ; bit 0 = nivel 2, bit 1 = nivel 3, bit 2 = nivel 4
ARVORE   = $1E3A        ; 2 bytes
VOLTA    = $1E3C
TEMP     = $1E3D
BONUS    = $1E3E        ; oitavos a mais no golpe de agora
MODO     = $1E3F        ; 0 = ficha, $80 = golpe
ESCOLHA  = $1E70
MARCA    = $1E7C
ULTIMO   = 100

.segment "CODIGO"
.export ficha, ponto, golpe, equipa, casa

.macro usa_7e
        phb
        lda #$7E
        pha
        plb
.endmacro

; ---- C2:0EDE, no calculo da ficha: A em 8 bits, X = 37 x (pessoa + 1) + 4, banco 7E ----
.a8
.i16
.macro cresce n, onde
        lda f:CRESCIMENTO+n,x
        sta f:$004202
        lda $FF
        sta f:$004203
        nop
        nop
        rep #$20
        .a16
        lda f:$004216
        lsr
        lsr
        lsr
        lsr
        sep #$20
        .a8
        clc
        adc onde
        cmp #$81
        bcc :+
        lda #$80                ; o teto do proprio jogo
:       sta onde
.endmacro

ficha:  lda a:$15EB,x           ; as duas instrucoes que o gancho cobriu
        sta $FE
        phx
        phy
        lda a:$15DF,x           ; nivel
        sta $FF
        rep #$20
        .a16
        lda a:$15D7,x           ; quem e
        and #$00FF
        cmp #14
        bcc :+
        jmp convidado           ; Banon, Leo e outros ficam como estao
:       asl
        pha                     ; 2 x
        asl
        pha                     ; 4 x
        asl
        asl
        clc
        adc 1,s
        adc 3,s
        tax                     ; 22 x
        sep #$20
        .a8
        lda f:$ED7CA6,x
        sta a:$11A6
        lda f:$ED7CA7,x
        sta a:$11A4
        lda f:$ED7CA8,x
        sta a:$11A2
        lda f:$ED7CA9,x
        sta a:$11A0
        plx
        cresce 0, a:$11A6
        cresce 1, a:$11A4
        cresce 2, a:$11A2
        cresce 3, a:$11A0
        plx
        bra do_esper
convidado:
        sep #$20
        .a8
do_esper:
        stz MODO
        rep #$20
        .a16
        lda 3,s                 ; o X de entrada
        tax
        sep #$20
        .a8
        lda a:$15F5,x
        jsr procura
        bcs :+
        jsr aplica
:       ply
        plx
        rtl

; ---- C2:5E6F, por pessoa viva: A = esper, $FB = pontos de magia da luta ----
ponto:  php
        phx
        pha
        cmp #27
        bcs fim_ponto
        usa_7e
        jsr marca
        rep #$20
        .a16
        lda 2,s
        and #$00FF
        tax
        sep #$20
        .a8
        lda PONTOS,x
        clc
        adc $FB
        bcs :+
        cmp #ULTIMO
        bcc :++
:       lda #ULTIMO
:       sta PONTOS,x
        plb
fim_ponto:
        pla
        plx
        plp
        rtl

; ---- C2:322E, depois das reliquias: X = quem ataca, $11B0 = dano ----
golpe:  php
        phb
        rep #$30
        .a16
        .i16
        pha
        phx
        phy
        sep #$20
        .a8
        lda #$7E
        pha
        plb
        rep #$20
        .a16
        txa
        and #$00FF
        cmp #8
        bcs fim_golpe           ; inimigo
        tax
        lda a:$3010,x
        tax
        sep #$20
        .a8
        lda #$80
        sta MODO
        stz BONUS
        lda a:$161E,x
        jsr procura
        bcs fim_golpe
        jsr aplica
        lda BONUS
        beq fim_golpe
        rep #$20
        .a16
        lda a:$11B0
        lsr
        lsr
        lsr
        sta ARVORE              ; um oitavo
        lda a:$11B0
:       clc
        adc ARVORE
        bcs cheio
        sep #$20
        .a8
        dec BONUS
        rep #$20
        .a16
        bne :-
        bra :+
cheio:  lda #$FFFF
:       sta a:$11B0
fim_golpe:
        rep #$30
        ply
        plx
        pla
        plb
        plp
        rtl

; ---- C3:2930, ao equipar ou tirar um esper no menu: refaz PV e PM maximos na hora ----
.a8
.i16
equipa: lda $E0
        sta a:$001E,y
refaz:  phx
        tdc
        lda $28
        tax
        lda $69,x
        jsl $C20E77
        plx
        lda $E0
        rts

; ---- C3:58CE, na tela do esper: Y com o cursor na linha 1, 2 ou 3 troca a casa do nivel 2, 3 ou 4 ----
casa:   jsr $5983               ; o que o gancho cobriu
        lda $09
        bit #$40
        beq fim_casa
        lda $4B
        beq fim_casa
        cmp #4
        bcs fim_casa
        usa_7e
        lda $99
        jsr procura
        bcs nao
        lda NIVEL
        cmp $4B
        bcc nao                 ; ainda nao chegou la
        rep #$20
        .a16
        lda $99
        and #$00FF
        pha
        and #$0007
        tax
        sep #$20
        .a8
        lda f:BITS,x
        sta TEMP
        rep #$20
        .a16
        pla
        lsr
        lsr
        lsr
        sta ARVORE              ; byte do esper
        lda $4B
        and #$00FF
        dec
        asl
        asl
        clc
        adc ARVORE
        tax
        sep #$20
        .a8
        lda ESCOLHA,x
        eor TEMP
        sta ESCOLHA,x
        plb
        jsr $0EB2               ; som de confirmar
        jmp refaz
nao:    plb
        jsr $0EC0               ; som de recusa
fim_casa:
        rts

; ---- comum: banco 7E, A em 8 bits, X e Y em 16 ----
; Zera o progresso se a marca nao esta la: save antigo ou jogo novo. Guarda A e X.
marca:  phx
        pha
        ldx #2
:       lda MARCA,x
        cmp f:LETRAS,x
        bne :+
        dex
        bpl :-
        bra :++++
:       ldx #26
:       stz PONTOS,x
        dex
        bpl :-
        ldx #11
:       stz ESCOLHA,x
        dex
        bpl :-
        lda f:LETRAS+2
        sta MARCA+2
        lda f:LETRAS
        sta MARCA
        lda f:LETRAS+1
        sta MARCA+1
:       pla
        plx
        rts
LETRAS: .byte "ESP"

; A = esper. Devolve NIVEL, ESCOLHAS e ARVORE, ou carry ligado se nao ha esper ou ele nao tem arvore.
procura:
        cmp #27
        bcs nenhum
        jsr marca
        rep #$20
        .a16
        and #$00FF
        tax
        sep #$20
        .a8
        lda f:INDICE,x
        cmp #$FF
        beq nenhum
        phx
        rep #$20
        .a16
        and #$00FF
        asl
        asl
        asl
        asl
        asl
        sta ARVORE              ; 32 bytes por arvore
        sep #$20
        .a8
        lda PONTOS,x
        ldx #0                  ; quantos degraus os pontos ja passaram
:       cmp f:DEGRAUS+1,x
        bcc :+
        inx
        cpx #4
        bcc :-
:       txa
        sta NIVEL
        ; escolhas: um bit de cada nivel
        rep #$20
        .a16
        lda 1,s
        and #$0007
        tax
        sep #$20
        .a8
        lda f:BITS,x
        sta TEMP
        rep #$20
        .a16
        pla
        lsr
        lsr
        lsr
        tax
        sep #$20
        .a8
        stz ESCOLHAS
        lda ESCOLHA,x
        and TEMP
        beq :+
        lda #1
        tsb ESCOLHAS
:       lda ESCOLHA+4,x
        and TEMP
        beq :+
        lda #2
        tsb ESCOLHAS
:       lda ESCOLHA+8,x
        and TEMP
        beq :+
        lda #4
        tsb ESCOLHAS
:       clc
        rts
nenhum: sec
        rts

; Passa por todas as casas ligadas, do nivel 1 ao atual. Casa 0 = nivel 1; 1 e 2 = nivel 2; ... ; 7 = Mestre.
aplica: stz VOLTA
proximo:
        lda VOLTA
        beq achou
        cmp #4
        bne :+
        lda #7
        bra achou
:       asl
        dec
        lsr ESCOLHAS
        adc #0
achou:  rep #$20
        .a16
        and #$00FF
        asl
        asl
        adc ARVORE
        tax
        sep #$20
        .a8
        jsr efeito
        inx
        inx
        jsr efeito
        lda VOLTA
        cmp NIVEL
        bcs :+
        inc VOLTA
        bra proximo
:       rts

; Um efeito, em ARVORES+X: tipo e valor.
efeito: lda f:ARVORES,x
        beq fim_efeito
        cmp #$C0
        bcs no_golpe
        bit MODO
        bmi fim_efeito
        pha
        rep #$20
        .a16
        and #$003F
        tay
        sep #$20
        .a8
        pla
        bmi liga
        rep #$20                ; $40 + lugar: soma em $11A0 + lugar
        .a16
        lda f:ARVORES+1,x
        and #$00FF
        clc
        adc $11A0,y
        sta $11A0,y
        sep #$20
        .a8
        rts
liga:   lda f:ARVORES+1,x       ; $80 + lugar: liga bits
        ora $11A0,y
        sta $11A0,y
fim_efeito:
        rts
no_golpe:
        bit MODO
        bpl fim_efeito
        pha
        lda $11A4
        lsr                     ; cura?
        pla
        bcs cura
        cmp #$C1
        beq fisico
        cmp #$C3
        bne fim_efeito
        lda f:ARVORES+1,x       ; $C3: golpe com este elemento, mais um quarto
        and $11A1
        beq fim_efeito
        lda #2
        bra soma
fisico: lda $11A3               ; $C1: golpe fisico, valor em oitavos
        bmi fim_efeito
        lda $11A2
        lsr
        bcc fim_efeito
        bra valor
cura:   cmp #$C2                ; $C2: cura, valor em oitavos
        bne fim_efeito
valor:  lda f:ARVORES+1,x
soma:   clc
        adc BONUS
        sta BONUS
        rts

BITS:   .byte 1,2,4,8,16,32,64,128

; ---- dados: tools/mods/evolucao_espers.py escreve, o programa le ----
.segment "DADOS"
        .byte "ARVORE01"
.include "dados.inc"

; ---- banco C2 ----
.segment "PONTE"
.export ponte_golpe, ponte_ponto
ponte_golpe:
        jsr $0D4A
        jsl golpe
        rts
ponte_ponto:
        jsl ponto
        jmp $602A
