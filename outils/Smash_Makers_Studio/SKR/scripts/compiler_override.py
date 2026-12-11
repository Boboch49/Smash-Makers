Import('env', 'projenv')
from pathlib import Path
import os
compiler=Path(env.PioPlatform().get_package_dir('toolchain-gccarmnoneeabi'))/'bin'
suffix='.exe' if os.name=='nt' else ''
for target in (env,projenv):
    target.Replace(**{key:str(compiler/('arm-none-eabi-'+tool+suffix)) for key,tool in [('CC','gcc'),('CXX','g++'),('AR','ar'),('RANLIB','ranlib'),('OBJCOPY','objcopy'),('SIZE','size')]})
    target.PrependENVPath('PATH',str(compiler))
    target.Append(CCFLAGS=['-include','stdint.h'])
# SMASH_FAST (par defaut) : compiler en -O2 (vitesse) au lieu de -Os (taille). Desactive si SMASH_FAST=0.
# Le -O2 passe dans les build flags est ecrase par le -Os du framework : on retire ici tous les -Os.
if 'SMASH_FAST=0' not in os.environ.get('PLATFORMIO_BUILD_FLAGS',''):
    def _no_os(flags):
        out=[]
        for f in flags:
            if isinstance(f,(list,tuple)):out.append(type(f)(_no_os(f)))
            elif f=='-Os':continue
            else:out.append(f)
        return out
    for target in (env,projenv):
        for key in ('CCFLAGS','CFLAGS','CXXFLAGS','ASFLAGS','LINKFLAGS'):
            if key in target:target.Replace(**{key:_no_os(list(target[key]))})
        target.Append(CCFLAGS=['-O2'],LINKFLAGS=['-O2'])
    print('SMASH_FAST : compilation -O2 (au lieu de -Os)')
