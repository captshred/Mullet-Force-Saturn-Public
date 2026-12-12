"""Build a temporary instrumented Yabause SCSP core from the repository pin."""
from pathlib import Path
import ctypes
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[2]
src = root / '.deps/sneaky-yabause/yabause/src'
lib = src / 'libretro'
pin = '8926b0c6c347f8c5c755911ddb0ac695420ffbf8'
assert subprocess.check_output(['git','rev-parse','HEAD'],cwd=src,text=True).strip()==pin
if sys.argv[2] not in ('original', 'short', 'runtime', 'stress', 'drums', 'dance', 'drop'):
    raise ValueError('unknown capture mode')
code = subprocess.check_output(['git','show','HEAD:yabause/src/scsp.c'],cwd=src,text=True)
original = code
target = src / 'scsp.c'
if target.read_text() != original:
    raise RuntimeError('Use a clean, dedicated Yabause checkout for capture')
code = code.replace('ScuSendSoundRequest ();','/* no host CPU */').replace('else if (Cs2Area->isaudio)', 'else if (0)')
code = code.replace('void\nscsp_update (s32', 'static s32 stems[3][2][735];\nvoid\nscsp_update (s32')
code = code.replace('      scsp_slot_update_p[(slot->lfofms', '''      int group = slot->sa==336988+34060 ? 1 : slot->sa==336988+57944 ? 2 : 0;
      scsp_bufL = stems[group][0];
      scsp_bufR = stems[group][1];
      scsp_slot_update_p[(slot->lfofms''',1)
code = code.replace('        scsp_update(bufL, bufR, scspsoundlen);','''   {
        memset(stems,0,sizeof(stems));
        scsp_update(bufL, bufR, scspsoundlen);
        fwrite(stems,1,sizeof(stems),stdout);
     }''')
code = code.replace('static void\nscsp_slot_keyon (slot_t *slot)', 'static int video_frame;\nstatic void\nscsp_slot_keyon (slot_t *slot)')
code = code.replace('      // set buffer, loop start/end address of the slot', r'      fprintf(stderr,"KEY %d %u\n",video_frame,slot->sa);',1)
code += '\n'+Path(__file__).with_name('fixture.inc').read_text()
if sys.argv[2] in ('runtime','stress','drums'):
    volume = int(re.search(r'SNEAKY_VOLUME=(\d+)', (root/'src/music.c').read_text())[1])
    code = code.replace('0x0500006c',hex(0x05000000+volume))
    if sys.argv[2]=='stress':
        code = '#define HEAVY_TEST 1\n'+code
    code = code.replace('int group = slot->sa==336988+34060 ? 1 : slot->sa==336988+57944 ? 2 : 0;', 'int group = slot->sa==371048 ? 1 : slot->sa==337544 ? 2 : 0;')
if sys.argv[2] in ('drums','dance','drop'):
    code = re.sub(r'int group = slot->sa[^;]+;',
                  'int group = slot->sa==376060 ? 0 : slot->sa==385004 ? 1 : slot->sa==394932 ? 2 : 3;', code)
    code = code.replace('stems[3]', 'stems[4]').replace('1,sizeof(stems),stdout','sizeof(stems[0]),3,stdout')
try:
    target.write_text(code)
    subprocess.run(['make','-j4'],cwd=lib,stdout=sys.stderr,check=True)
finally:
    target.write_bytes(subprocess.check_output(['git','show','HEAD:yabause/src/scsp.c'],cwd=src))
ram=bytearray(524288)
def put(addr,path):
    data=(root/path).read_bytes()
    ram[addr:addr+len(data)]=data
put(0,'.deps/joengine/Compiler/COMMON/SGL_302j/INC/SDDRVS.TSK')
put(0xa000,'assets/cd/CUSTOM.MAP')
ram[0xa030:0xa040]=bytes.fromhex('0701edc480000084 ffffffffffffffff')
ram[0x4e1]=0
put(0x24580,'assets/cd/FX.SEQ')
put(0x246f0,'assets/cd/FX.TON')
put(0x1edc4,'assets/dance-metal/DANCELD.TON')
put(0x5245c,'assets/cd/STAGE.TON')
put(0x43be0,'tools/sneaky-preview/SNEAKY.SEQ')
if sys.argv[2]=='short':
    sys.path.insert(0,str(root/'tools'))
    from hat import revise, ADDRESS, BANK
    tone,score=revise((root/'assets/cd/STAGE.TON').read_bytes(),bytes(ram[0x43be0:0x43be0+4204]))
    ram[0x43be0:0x43be0+len(score)]=score
    ram[ADDRESS:ADDRESS+len(tone)]=tone
    ram[0xa038:0xa048]=bytes([BANK])+ADDRESS.to_bytes(3,'big')+bytes([128])+len(tone).to_bytes(3,'big')+b'\xff'*8
    print('alias bytes',len(tone),file=sys.stderr)
if sys.argv[2] in ('runtime','stress','drums'):
    from runtime import BASE, BANK, OUTPUT, pack
    seq,tone=pack()
    assert OUTPUT.read_bytes()==seq+tone
    put(BASE,OUTPUT)
    # Exercise the complete hybrid map including the last bank and terminator.
    entries=[(2,478776,27004),(0x12,505780,168),(4,505948,7676),
             (5,0x50490,176),(6,513624,7100),(0x13,520724,2288),
             (0x14,0x1c580,10308),(7,0x1edc4,132),(BANK,BASE+len(seq),len(tone))]
    for i,(bank,address,size) in enumerate(entries):
        at=0xa030+8*i
        ram[at:at+8]=bytes([bank])+address.to_bytes(3,'big')+bytes([128])+size.to_bytes(3,'big')
    ram[0xa078:0xa080]=b'\xff'*8
if sys.argv[2]=='dance':
    put(0x43be0,'assets/music-sustain/DANCELP.SEQ')
if sys.argv[2]=='drop':
    put(0x43be0,'assets/mega-arcade/ARCADE.SEQ')
ctypes.CDLL(str(lib/'yabause_libretro.so')).retro_sneaky(bytes(ram),int(sys.argv[1]))
