"""desmonta.py INICIO FIM [m8 x8]: desmonta 65816 da ROM (enderecos hex no arquivo, C0=0). Segue REP/SEP."""
import sys,os
R=open(os.environ['AP_ROM'],'rb').read()
N=("BRK ORAix COP ORAs TSB ORAd ASLd ORAil PHP ORA# ASL PHD TSBa ORAa ASLa ORAl BPL ORAiy ORAi ORAsy TRB ORAdx ASLdx ORAily CLC ORAay INC TCS TRBa ORAax ASLax ORAlx JSRa ANDix JSLl ANDs BITd ANDd ROLd ANDil PLP AND# ROL PLD BITa ANDa ROLa ANDl BMI ANDiy ANDi ANDsy BITdx ANDdx ROLdx ANDily SEC ANDay DEC TSC BITax ANDax ROLax ANDlx RTI EORix WDM EORs MVP EORd LSRd EORil PHA EOR# LSR PHK JMPa EORa LSRa EORl BVC EORiy EORi EORsy MVN EORdx LSRdx EORily CLI EORay PHY TCD JMPl EORax LSRax EORlx RTS ADCix PER ADCs STZd ADCd RORd ADCil PLA ADC# ROR RTL JMPi ADCa RORa ADCl BVS ADCiy ADCi ADCsy STZdx ADCdx RORdx ADCily SEI ADCay PLY TDC JMPix ADCax RORax ADClx BRA STAix BRL STAs STYd STAd STXd STAil DEY BIT# TXA PHB STYa STAa STXa STAl BCC STAiy STAi STAsy STYdx STAdx STXdy STAily TYA STAay TXS TXY STZa STAax STZax STAlx LDY# LDAix LDX# LDAs LDYd LDAd LDXd LDAil TAY LDA# TAX PLB LDYa LDAa LDXa LDAl BCS LDAiy LDAi LDAsy LDYdx LDAdx LDXdy LDAily CLV LDAay TSX TYX LDYax LDAax LDXay LDAlx CPY# CMPix REP CMPs CPYd CMPd DECd CMPil INY CMP# DEX WAI CPYa CMPa DECa CMPl BNE CMPiy CMPi CMPsy PEI CMPdx DECdx CMPily CLD CMPay PHX STP JMPil CMPax DECax CMPlx CPX# SBCix SEP SBCs CPXd SBCd INCd SBCil INX SBC# NOP XBA CPXa SBCa INCa SBCl BEQ SBCiy SBCi SBCsy PEA SBCdx INCdx SBCily SED SBCay PLX XCE JSRix SBCax INCax SBClx").split()
a,b=int(sys.argv[1],16),int(sys.argv[2],16); m=len(sys.argv)<4 or sys.argv[3]!='m16'; x='x8' in sys.argv
while a<b:
    o=R[a]; n=N[o]; f=n[3:]; op=n[:3]
    if n in('PER','BRL','PEA') or f in('a','ax','ay') or n in('JMPi','JMPix','JMPil','JSRix'): l=3
    elif f in('l','lx'): l=4
    elif n in('MVP','MVN'): l=3
    elif f=='#': l=2+(not(x if op in('LDX','LDY','CPX','CPY') else m))
    elif f or n in('BRK','COP','WDM','REP','SEP','PEI','BPL','BMI','BVC','BVS','BRA','BCC','BCS','BNE','BEQ','TSB','TRB'): l=2
    else: l=1
    v=int.from_bytes(R[a+1:a+l],'little') if l>1 else None
    if op in('BPL','BMI','BVC','BVS','BRA','BCC','BCS','BNE','BEQ') : t='%06X'%(0xC00000+a+2+(v-256 if v>127 else v))
    elif n=='BRL': t='%06X'%(0xC00000+a+3+(v-65536 if v>32767 else v))
    else: t='' if v is None else ('#' if f=='#' or n in('REP','SEP') else '')+'%0*X'%(2*(l-1),v)+(','+f if f not in('','a','d','l','#') else '')
    print('%06X %-11s %s %s'%(0xC00000+a,R[a:a+l].hex(' '),op,t))
    if n=='REP': m=m and not v&0x20; x=x and not v&0x10
    if n=='SEP': m=m or bool(v&0x20); x=x or bool(v&0x10)
    a+=l
