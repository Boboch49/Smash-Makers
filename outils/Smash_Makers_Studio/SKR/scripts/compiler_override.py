Import('env', 'projenv')
from pathlib import Path
import os
compiler=Path(env.PioPlatform().get_package_dir('toolchain-gccarmnoneeabi'))/'bin'
suffix='.exe' if os.name=='nt' else ''
for target in (env,projenv):
    target.Replace(**{key:str(compiler/('arm-none-eabi-'+tool+suffix)) for key,tool in [('CC','gcc'),('CXX','g++'),('AR','ar'),('RANLIB','ranlib'),('OBJCOPY','objcopy'),('SIZE','size')]})
    target.PrependENVPath('PATH',str(compiler))
    target.Append(CCFLAGS=['-include','stdint.h'])
