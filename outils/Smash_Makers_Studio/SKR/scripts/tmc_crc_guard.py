Import('env')
from pathlib import Path
lib=Path(env.subst('$PROJECT_LIBDEPS_DIR'))/env.subst('$PIOENV')/'TMCStepper/src/source'
p=lib/'TMC2208Stepper.cpp'
if not p.exists():raise RuntimeError('Source TMCStepper introuvable pour correction CRC')
s=p.read_text()
old='if ((crc != static_cast<uint8_t>(out)) || crc == 0 ) {'
new='if (!smashTmcFrameValid(out_datagram, datagram[2], crc)) {'
if old in s:
 s='#include "smash_uart_frame_validation.h"\n'+s.replace(old,new)
 p.write_text(s)
elif new not in s:raise RuntimeError('Version TMCStepper inattendue : controle CRC non applique')
(lib/'smash_uart_frame_validation.h').write_bytes((Path(env.subst('$PROJECT_DIR'))/'src/smash_uart_frame_validation.h').read_bytes())
print('SMASH UART: validation stricte entete/registre/CRC, CRC zero valide accepte')
