# tiny 8080/8085 assembler for the t80sv 8085 interrupt bench; writes prog.hex and expected.txt
import sys
out = sys.argv[1]
mem = bytearray(65536); pc = 0; labels = {}; fix = []
def org(a):
    global pc; pc = a
def L(n): labels[n] = pc
def b(*v):
    global pc
    for x in v:
        if isinstance(x, str): fix.append((pc, x)); mem[pc] = 0; mem[pc+1] = 0; pc += 2
        else: mem[pc] = x & 0xFF; pc += 1
def LXI_SP(v): b(0x31, v & 0xFF, v >> 8)
def LXI_H(v):  b(0x21, v & 0xFF, v >> 8)
def JMP(l):    b(0xC3, l)
def MVI(n):    b(0x3E, n)
def OUT(cmd):  MVI(cmd); b(0xD3, 0x10)
def LOG():     b(0x77, 0x23)              # MOV M,A ; INX H
def MARK(m):   MVI(m); LOG()
def RIMLOG():  b(0x20); LOG()             # RIM ; log A
SIM=lambda: b(0x30); EI=lambda: b(0xFB); DI=lambda: b(0xF3); NOP=lambda: b(0x00); HLT=lambda: b(0x76); RET=lambda: b(0xC9)

org(0x0000); LXI_SP(0xF000); JMP('main')
org(0x0024); JMP('trap')
org(0x002C); JMP('r55')
org(0x0034); JMP('r65')
org(0x003C); JMP('r75')
org(0x0100)
L('trap'); MARK(0xCE); RIMLOG(); RIMLOG(); OUT(9); EI(); RET()
L('r55');  MARK(0xC5); RIMLOG(); OUT(5); EI(); RET()
L('r65');  MARK(0xC6); RIMLOG(); OUT(3); EI(); RET()
L('r75');  MARK(0xC7); RIMLOG(); EI(); RET()
org(0x0200)
L('main'); LXI_H(0x8000)
# M0 SOD: SOE + SOD = 1, MSE = 0 (masks unchanged); the bench checks the SOD pin
MVI(0xC0); SIM(); OUT(11)
# M1 reset state: masks 111, IE 0
MARK(0xA1); RIMLOG()
# M2 SID on RIM bit 7
OUT(7); MARK(0xA2); RIMLOG(); OUT(8)
# M1b RST 7.5 edge sets I7.5 even masked; SIM R7.5 (A4) clears it
OUT(1); NOP(); NOP(); MARK(0xA3); RIMLOG(); MVI(0x10); SIM(); MARK(0xA3); RIMLOG()
# M3 masks 011 (7.5 open), EI, RST 7.5 pulse -> 003C
MVI(0x0B); SIM(); EI(); NOP(); OUT(1); NOP(); NOP(); NOP()
# M4 RST 6.5 high but masked: RIM shows I6.5 + IE
OUT(2); NOP(); NOP(); MARK(0xA4); RIMLOG()
# M5 unmask 6.5 -> 0034 (ISR drops the pin)
MVI(0x09); SIM(); NOP(); NOP(); NOP()
# M6 priority: 5.5 + 6.5 high, 7.5 pulse, all open -> 7.5, 6.5, 5.5
DI(); MVI(0x08); SIM(); OUT(4); OUT(2); OUT(1); EI(); NOP(); NOP(); NOP(); NOP(); NOP()
# M7 TRAP with IE = 1 -> 0024; first RIM IE = 1 (pre-TRAP), second IE = 0
OUT(6); NOP(); NOP(); NOP()
# M8 TRAP with IE = 0
DI(); OUT(6); NOP(); NOP(); NOP()
# M9 HALT woken by a delayed RST 7.5: return address = after HLT
OUT(10); EI(); HLT(); L('after_hlt'); MARK(0xA9)
# M10 EI delay: 5.5 high with IE 0, EI, MVI: taken after the MVI
DI(); OUT(4); EI(); MVI(0xEE); L('after_mvi'); NOP(); NOP(); NOP()
# end
b(0x32, 0x00, 0x90); L('done'); JMP('done')
for a, l in fix: mem[a] = labels[l] & 0xFF; mem[a+1] = labels[l] >> 8
open(out + '/prog.hex', 'w').write('\n'.join('%02x' % x for x in mem) + '\n')
exp = [0xA1,0x07, 0xA2,0x87, 0xA3,0x47, 0xA3,0x07, 0xC7,0x03, 0xA4,0x2B, 0xC6,0x21,
       0xC7,0x30, 0xC6,0x30, 0xC5,0x10, 0xCE,0x08,0x00, 0xCE,0x00,0x00, 0xC7,0x00, 0xA9, 0xC5,0x10]
open(out + '/expected.txt', 'w').write(' '.join('%02x' % x for x in exp) + '\n' +
    'after_hlt %04x\nafter_mvi %04x\n' % (labels['after_hlt'], labels['after_mvi']))
print('ok', {k: hex(v) for k, v in labels.items()})
