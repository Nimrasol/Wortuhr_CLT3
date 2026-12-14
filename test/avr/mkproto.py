import re,sys
src=open(sys.argv[1],encoding='utf-8').read()
protos=[]
for m in re.finditer(r'^(void|bool|boolean|byte|int|unsigned int|unsigned long)\s+([A-Za-z_]\w*)\s*\(([^)]*)\)\s*\{', src, re.M):
    if m.group(2) in ('setup','loop'): continue
    protos.append(f"{m.group(1)} {m.group(2)}({m.group(3)});")
# Prototypen nach dem letzten #include am Dateianfang einfuegen (wie arduino-builder)
idx=src.index('#include "src/core/Debug.h"')
idx=src.index('\n',idx)+1
out='#include <Arduino.h>\n'+src[:idx]+'\n'.join(protos)+'\n'+src[idx:]
open(sys.argv[2],'w',encoding='utf-8').write(out)
print(len(protos),'prototypes')
