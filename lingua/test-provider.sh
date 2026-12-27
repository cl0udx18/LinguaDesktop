#!/bin/bash
set -eu
src="$(realpath "$(dirname "$0")")"
cd "$1"
python3 - "$src" <<'PY'
import shlex,subprocess,sys
target='Telegram/CMakeFiles/Telegram.dir/SourceFiles/history/view/history_view_translate_tracker.cpp.o'
cmd=shlex.split(subprocess.check_output(['ninja','-t','commands',target],text=True).splitlines()[-1])
target='Telegram/lib_ui/CMakeFiles/lib_ui.dir/ui/text/text_entity.cpp.o'
entity=shlex.split(subprocess.check_output(['ninja','-t','commands',target],text=True).splitlines()[-1])
subprocess.check_call(entity[:entity.index('-MD')]+['-ffunction-sections','-fdata-sections','-c',entity[-1],'-o','provider_entity.o'])
sys.exit(subprocess.call(cmd[:cmd.index('-MD')]+['-c',sys.argv[1]+'/test_provider.cpp','-o','provider_test.o']))
PY
clang++ -fuse-ld=lld provider_test.o -o provider_test -Wl,--gc-sections provider_entity.o Telegram/lib_base/liblib_base.a $(pkg-config --libs Qt6Widgets) -pthread
