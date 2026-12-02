"""Build the actual LVGL UI for browsers. Requires Emscripten 4.0.20, LVGL 9.5.0."""
import argparse, pathlib, subprocess
ROOT=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--emcc',default='emcc');p.add_argument('--lvgl',type=pathlib.Path,required=True);a=p.parse_args()
out=ROOT/'web/demo';out.mkdir(parents=True,exist_ok=True)
build=ROOT/'.build/demo';build.mkdir(parents=True,exist_ok=True)
ui=ROOT/'klipper/KLIPPER_ESP32_SCREEN'
cfg=(ui/'config/lv_conf.h').read_text().replace('(32 * 1024U)','(8 * 1024 * 1024U)')
(build/'lv_conf.h').write_text(cfg)
args=['-O2','-DDECK_DEMO=1','-DLV_CONF_INCLUDE_SIMPLE','-I'+str(build),'-I'+str(ui),'-I'+str(a.lvgl),'-I'+str(a.lvgl/'src'),str(ROOT/'demo/main.c'),str(ui/'ui_deck.c')]
args += [str(f) for f in (ui/'src/fonts').glob('*.c')]
args += [str(f) for f in (a.lvgl/'src').rglob('*.c')]
args += ['-sALLOW_MEMORY_GROWTH=1','-sEXPORTED_FUNCTIONS=["_main","_demo_pointer","_demo_page","_demo_reset"]','-sEXPORTED_RUNTIME_METHODS=["ccall"]','-o',str(out/'deck.js')]
rsp=build/'args.rsp';rsp.write_text('\n'.join('"'+s.replace('\\','/')+'"' if not s.startswith('-s') else s for s in args))
subprocess.run([a.emcc,'@'+str(rsp)],check=True)
