# offset.py  (post-script)
# Le bootloader de la SKR mini E3 V3.0 occupe 0x08000000-0x08001FFF.
# Le firmware doit donc être lié et démarrer à 0x08002000 :
#   - LD_FLASH_OFFSET   : début de la flash dans le script de l'éditeur de liens
#   - VECT_TAB_OFFSET   : table des vecteurs d'interruption déplacée d'autant
#   - LD_MAX_DATA_SIZE  : RAM réduite de 40 octets (réserve pour le bootloader)
Import("env")

board = env.BoardConfig()
offset = board.get("build.offset", "0x2000")
ram = board.get("upload.maximum_ram_size", None)

# VECT_TAB_OFFSET : remplace la définition existante
for define in list(env["CPPDEFINES"]):
    name = define[0] if isinstance(define, (list, tuple)) else define
    if name == "VECT_TAB_OFFSET":
        env["CPPDEFINES"].remove(define)
env["CPPDEFINES"].append(("VECT_TAB_OFFSET", offset))

# Options de l'éditeur de liens
found_off = False
for i, flag in enumerate(env["LINKFLAGS"]):
    if "-Wl,--defsym=LD_FLASH_OFFSET" in flag:
        env["LINKFLAGS"][i] = "-Wl,--defsym=LD_FLASH_OFFSET=" + offset
        found_off = True
    if ram and "-Wl,--defsym=LD_MAX_DATA_SIZE" in flag:
        env["LINKFLAGS"][i] = "-Wl,--defsym=LD_MAX_DATA_SIZE=" + str(int(ram) - 40)
if not found_off:
    env.Append(LINKFLAGS=["-Wl,--defsym=LD_FLASH_OFFSET=" + offset])

print("[offset] firmware relocalisé à +%s" % offset)
