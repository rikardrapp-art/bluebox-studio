#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p build
CC=${ARM_CC:-arm-none-eabi-gcc}
OBJCOPY=${ARM_OBJCOPY:-arm-none-eabi-objcopy}
NM=${ARM_NM:-arm-none-eabi-nm}
# Hot DSP loops (tape_fast_m7.c, dsp_fast_m7.c) build at -O2; all other M7
# code stays at -Os. No fast-math: float semantics are unchanged.
M7_FLAGS="-mcpu=cortex-m7 -mfpu=fpv5-d16 -mthumb -mfloat-abi=hard -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall -Wextra -Werror"
for core in 7 4; do
  if [ "$core" = 7 ]; then FPU=fpv5-d16; else FPU=fpv4-sp-d16; fi
  "$CC" -mcpu="cortex-m$core" -mfpu="$FPU" -mthumb -mfloat-abi=hard -Os \
    -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 \
    -T "src/cm$core.ld" -o "build/cm$core.elf" "src/cm${core}_cpu.c"
  "$OBJCOPY" -O binary -j .cave "build/cm$core.elf" "build/cm$core.bin"
  "$NM" "build/cm$core.elf" > "build/cm$core.symbols"
done
# File -> Add's file length (POINTER_CLIPS.md): own M4 payload at 0x0809C800.
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 -T src/wav4.ld -o build/wav4.elf src/wav_m4.c
"$OBJCOPY" -O binary -j .cave build/wav4.elf build/wav4.bin
"$NM" build/wav4.elf > build/wav4.symbols
# Card work on PcmThread (sd_m4.h): own M4 payload at 0x080CB800; clip4 gets its
# wav_ticks, which runs wav4's on that thread.
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 \
  -Wl,--defsym=wav_ticks=0x$(awk '$3=="wav_ticks"{print $1}' build/wav4.symbols) \
  -T src/sd4.ld -o build/sd4.elf src/sd_m4.c
"$OBJCOPY" -O binary -j .cave build/sd4.elf build/sd4.bin
"$NM" build/sd4.elf > build/sd4.symbols
# Pointer clips (POINTER_CLIPS.md): own M4 payload at 0x0809E000, after the cue icons.
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 \
  -Wl,--defsym=wav_ticks=0x$(awk '$3=="sd_wav_ticks"{print $1}' build/sd4.symbols) \
  -Wl,--defsym=theme_knob_pixel=0x$(awk '$3=="theme_knob_pixel"{print $1}' build/cm4.symbols) \
  -T src/clip4.ld -o build/clip4.elf src/clip_m4.c
"$OBJCOPY" -O binary -j .cave build/clip4.elf build/clip4.bin
"$OBJCOPY" -O binary -j .cave2 build/clip4.elf build/clip4b.bin
"$OBJCOPY" -O binary -j .cave3 build/clip4.elf build/clip4c.bin
"$OBJCOPY" -O binary -j .cave4 build/clip4.elf build/clip4d.bin
"$NM" build/clip4.elf > build/clip4.symbols
# Auto Disarm (DISARM.md): own M4 payload at 0x0809DC00, end of the cue icon cave.
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 -T src/disarm4.ld -o build/disarm4.elf src/disarm_m4.c
"$OBJCOPY" -O binary -j .cave build/disarm4.elf build/disarm4.bin
"$OBJCOPY" -O binary -j .cave2 build/disarm4.elf build/disarm4b.bin
"$NM" build/disarm4.elf > build/disarm4.symbols
# PC map experiment: separate M4 payload so Cobalt's cm4 layout is unchanged.
# Automation (AUTOMATION.md): own M4 payload at 0x080CC000; before the EDIT page and the PC map, which call it.
for f in auto_m4 lfo_m4; do
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -c -o build/$f.o src/$f.c
done
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 \
  -Wl,--defsym=cv_knob=0x$(awk '$3=="cv_knob"{print $1}' build/clip4.symbols) \
  -Wl,--defsym=stock_text=0x$(awk '$3=="stock_text"{print $1}' build/clip4.symbols) \
  -T src/auto4.ld -o build/auto4.elf build/auto_m4.o build/lfo_m4.o
"$OBJCOPY" -O binary -j .cave build/auto4.elf build/auto4.bin
"$OBJCOPY" -O binary -j .cave2 build/auto4.elf build/auto4b.bin
"$NM" build/auto4.elf > build/auto4.symbols
"$OBJCOPY" -O binary -j .cave3 build/auto4.elf build/auto4c.bin
cp build/auto4.symbols build/auto4b.symbols
cp build/auto4.symbols build/auto4c.symbols
AUTO_SYMS=""
for s in auto_main auto_is_on auto_word auto_text auto_button auto_clear auto_wipe auto_boot auto_save auto_load auto_view_op auto_view_due auto_view_paint auto_draw auto_marks auto_clip auto_move lfo_op lfo_drag lfo_lit lfo_due lfo_paint; do
  a=$(awk -v s=$s '$3==s{print $1}' build/auto4.symbols)
  [ -n "$a" ] || { echo "auto4: symbol $s missing" >&2; exit 1; }
  AUTO_SYMS="$AUTO_SYMS -Wl,--defsym=$s=0x$a"
done
# EDIT page (needs clip4); before the PC map, which calls edit_action.
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 \
  -Wl,--defsym=clip_button=0x$(awk '$3=="clip_button"{print $1}' build/clip4.symbols) \
  -Wl,--defsym=clip_paint=0x$(awk '$3=="clip_paint"{print $1}' build/clip4.symbols) \
  -Wl,--defsym=clip_view_paint=0x$(awk '$3=="clip_view_paint"{print $1}' build/clip4.symbols) \
  -Wl,--defsym=clip_view_op=0x$(awk '$3=="clip_view_op"{print $1}' build/clip4.symbols) \
  -Wl,--defsym=clip_edge=0x$(awk '$3=="clip_edge"{print $1}' build/clip4.symbols) \
  $AUTO_SYMS \
  -T src/edit4.ld -o build/edit4.elf src/edit_page_m4.c
"$OBJCOPY" -O binary -j .cave build/edit4.elf build/edit4.bin
"$OBJCOPY" -O binary -j .cave2 build/edit4.elf build/edit4b.bin
"$OBJCOPY" -O binary -j .cave3 build/edit4.elf build/edit4c.bin
"$NM" build/edit4.elf > build/edit4.symbols
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 \
  -Wl,--defsym=sat_defs=0x$(awk '$3=="sat_defs"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=cpu_present=0x$(awk '$3=="cpu_present"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=ext_rows=0x$(awk '$3=="ext_rows"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=gate_learn_def=0x$(awk '$3=="gate_learn_def"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=gate_learn_value=0x$(awk '$3=="gate_learn_value"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=gate_learn_press=0x$(awk '$3=="gate_learn_press"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=ext_knob=0x$(awk '$3=="ext_knob"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=dly_choose_action=0x$(awk '$3=="dly_choose_action"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=dly_param_from_m7=0x$(awk '$3=="dly_param_from_m7"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=clip_defs=0x$(awk '$3=="clip_defs"{print $1}' build/clip4.symbols) \
  -Wl,--defsym=clip_tick=0x$(awk '$3=="clip_tick"{print $1}' build/clip4.symbols) \
  -Wl,--defsym=disarm_tick=0x$(awk '$3=="disarm_tick"{print $1}' build/disarm4.symbols) \
  -Wl,--defsym=edit_action=0x$(awk '$3=="edit_action"{print $1}' build/edit4.symbols) \
  $AUTO_SYMS \
  -T src/pcm4.ld -o build/pcm4.elf src/pc_m4.c
"$OBJCOPY" -O binary -j .cave build/pcm4.elf build/pcm4.bin
"$OBJCOPY" -O binary -j .cave2 build/pcm4.elf build/pcm4b.bin
"$NM" build/pcm4.elf > build/pcm4.symbols
# alpha.6 overdub fix: in-place PCM24 loops for the stock 0x081-page bodies.
"$OBJCOPY" -O binary -j .pcmhot build/cm4.elf build/pcmhot.bin
"$OBJCOPY" -O binary -j .pcmdm build/cm4.elf build/pcmdm.bin
"$OBJCOPY" -O binary -j .pcmds build/cm4.elf build/pcmds.bin
"$CC" $M7_FLAGS -Os -c -o build/gr7_main.o src/gr_m7.c
"$CC" $M7_FLAGS -O2 -fno-tree-loop-distribute-patterns -c -o build/gr7_fast.o src/tape_fast_m7.c
"$CC" $M7_FLAGS -Wl,--build-id=none,-e,0 -T src/gr7.ld \
  -o build/gr7.elf build/gr7_main.o build/gr7_fast.o
"$OBJCOPY" -O binary -j .cave build/gr7.elf build/gr7.bin
"$NM" build/gr7.elf > build/gr7.symbols
"$CC" $M7_FLAGS -Os -c -o build/delay7_main.o src/delay_m7.c
"$CC" $M7_FLAGS -O2 -fno-tree-loop-distribute-patterns -c -o build/delay7_fast.o src/dsp_fast_m7.c
# Automation playback (AUTOMATION.md): own M7 payload at 0x080CF000, called by duck7's rb_mix.
"$CC" $M7_FLAGS -O2 -Wl,--build-id=none,-e,0 -T src/auto7.ld -o build/auto7.elf src/auto_m7.c src/lfo_m7.c
"$OBJCOPY" -O binary -j .cave build/auto7.elf build/auto7.bin
"$NM" build/auto7.elf > build/auto7.symbols
# FX duck engine (duck_engine_m7.c) and external insert (ext_insert_m7.c): their own M7 payload (src/duck7.ld), built
# before the delay, which calls it.
"$CC" $M7_FLAGS -Os -Wl,--build-id=none,-e,0 -Wl,--defsym=auto_block=0x$(awk '$3=="auto_block"{print $1}' build/auto7.symbols) -Wl,--defsym=auto_events=0x$(awk '$3=="auto_events"{print $1}' build/auto7.symbols) -Wl,--defsym=lfo_run=0x$(awk '$3=="lfo_run"{print $1}' build/auto7.symbols) -T src/duck7.ld -o build/duck7.elf src/duck_engine_m7.c src/ext_insert_m7.c src/rec_bypass_m7.c
"$OBJCOPY" -O binary -j .cave build/duck7.elf build/duck7.bin
"$NM" build/duck7.elf > build/duck7.symbols
DUCK_SYMS=""
for s in duck_event1 duck_allocate duck_fx1 duck_reverb; do
  a=$(awk -v s=$s '$3==s{print $1}' build/duck7.symbols)
  [ -n "$a" ] || { echo "duck7: symbol $s missing" >&2; exit 1; }
  DUCK_SYMS="$DUCK_SYMS -Wl,--defsym=$s=0x$a"
done
"$CC" $M7_FLAGS -Wl,--build-id=none,-e,0 $DUCK_SYMS -T src/delay7.ld \
  -o build/delay7.elf build/delay7_main.o build/delay7_fast.o
"$OBJCOPY" -O binary -j .cave build/delay7.elf build/delay7.bin
"$NM" build/delay7.elf > build/delay7.symbols
"$CC" $M7_FLAGS -Os -c -o build/gate7_main.o src/gate_m7.c
"$CC" $M7_FLAGS -O2 -fno-tree-loop-distribute-patterns -c -o build/insert7_fast.o src/insert_fast_m7.c
"$CC" $M7_FLAGS -Wl,--build-id=none,-e,0 -T src/gate7.ld \
  -o build/gate7.elf build/gate7_main.o build/insert7_fast.o
"$OBJCOPY" -O binary -j .cave build/gate7.elf build/gate7.bin
"$NM" build/gate7.elf > build/gate7.symbols
"$CC" -mcpu=cortex-m7 -mfpu=fpv5-d16 -mthumb -mfloat-abi=hard -Os \
  -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables \
  -Wall -Wextra -Werror -Wl,--build-id=none,-e,0 -T src/cue7.ld \
  -Wl,--defsym=ext_event=0x$(awk '$3=="ext_event"{print $1}' build/duck7.symbols) \
  -Wl,--defsym=ext_output=0x$(awk '$3=="ext_output"{print $1}' build/duck7.symbols) \
  -Wl,--defsym=rb_mix=0x$(awk '$3=="rb_mix"{print $1}' build/duck7.symbols) \
  -o build/cue7.elf src/cue_m7.c
"$OBJCOPY" -O binary -j .cave build/cue7.elf build/cue7.bin
"$NM" build/cue7.elf > build/cue7.symbols
# Transport loop (LOOP.md): own M7 payload at 0x0809A000, after the cue code.
[ "$(wc -c < build/cue7.bin)" -le $((0x08099000-0x08098000)) ] || { echo "cue7 grew into the EDIT timeline cave" >&2; exit 1; }
"$CC" $M7_FLAGS -Os -Wl,--build-id=none,-e,0 -T src/loop7.ld -o build/loop7.elf src/loop_m7.c src/fade_m7.c
"$OBJCOPY" -O binary -j .cave build/loop7.elf build/loop7.bin
"$NM" build/loop7.elf > build/loop7.symbols
"$CC" -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mthumb -mfloat-abi=hard -Os   -ffreestanding -nostdlib -fno-builtin -fno-unwind-tables -fno-asynchronous-unwind-tables   -Wall -Wextra -Werror -Wl,--build-id=none,-e,0   -Wl,--defsym=pc_present=0x$(awk '$3=="pc_present"{print $1}' build/pcm4.symbols)   -Wl,--defsym=gate_ui_tick=0x$(awk '$3=="gate_ui_tick"{print $1}' build/cm4.symbols) \
  -Wl,--defsym=theme_knob_palette=0x$(awk '$3=="theme_knob_palette"{print $1}' build/cm4.symbols)   -T src/cue4.ld -o build/cue4.elf src/cue_m4.c
"$OBJCOPY" -O binary -j .cave build/cue4.elf build/cue4.bin
"$NM" build/cue4.elf > build/cue4.symbols
rm -f build/gr7_main.o build/gr7_fast.o build/delay7_main.o build/delay7_fast.o build/gate7_main.o build/insert7_fast.o
python3 tools/make_release.py "$@"
