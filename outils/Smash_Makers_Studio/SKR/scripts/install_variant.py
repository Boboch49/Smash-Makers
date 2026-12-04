# install_variant.py  (pre-script)
# Copie le variant de carte "variants/STM32G0xx/SKR_MINI_E3_V3" de ce projet
# dans le dossier "variants" du cœur Arduino STM32, pour que PlatformIO le trouve
Import("env")
import os, shutil

board = env.BoardConfig()
variant = board.get("build.variant")            # ex. "STM32G0xx/SKR_MINI_E3_V3"
platform = env.PioPlatform()
framework_dir = platform.get_package_dir("framework-arduinoststm32")
assert framework_dir and os.path.isdir(framework_dir), "framework-arduinoststm32 introuvable"

src = os.path.join(env.subst("$PROJECT_DIR"), "variants", variant)
dst = os.path.join(framework_dir, "variants", variant)
assert os.path.isdir(src), "variant source introuvable : " + src

# Copy in place: do not recursively delete an external framework directory.
variant_root=os.path.realpath(os.path.join(framework_dir,"variants"))
dst=os.path.realpath(dst)
assert os.path.commonpath([variant_root,dst])==variant_root and dst!=variant_root,"variant destination outside framework variants"
shutil.copytree(src,dst,dirs_exist_ok=True)
print("[install_variant] %s -> %s" % (src, dst))
