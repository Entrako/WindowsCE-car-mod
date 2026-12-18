#!/bin/zsh
# Installs the full-screen player (PLAYER.EXE + patched HOME 0.9i-p) on the car. Backups: *.09i on the car.
set -e
cd "$(dirname "$0")"
: "${HG_HOST:?set HG_HOST to the car's address}"
H="$PWD/../../tools/hgcar.py"
big() { python3 - "$1" "$2" "$(dirname "$H")" <<'P'
import sys,time; sys.path.insert(0,sys.argv[3]); import hgcar
d=open(sys.argv[1],'rb').read(); t=time.time()
print(hgcar.call('/put',data=d,timeout=1800,p=sys.argv[2]).decode().strip(), '%.0f s'%(time.time()-t))
P
}
python3 $H ls /DiskA3/dev | grep -q vid1.raw && python3 $H rm /DiskA3/dev/vid1.raw || true
big player_bg1.raw /DiskA3/home/player_bg1.raw
big player_ui.bin /DiskA3/home/player_ui.bin
python3 $H put player_fonts.bin /DiskA3/home/player_fonts.bin
python3 $H put PLAYER.EXE /DiskA3/home/PLAYER.EXE
python3 $H put HOME_09i_player.EXE /DiskA3/dev/HOME_new.EXE
python3 $H put home.ini /DiskA3/dev/home_new.ini
python3 $H put home_blue.ini /DiskA3/dev/home_blue_new.ini
P=$(python3 $H ps | awk '$3=="HOME.EXE"{print $1}'); [ -n "$P" ] && python3 $H kill $P
python3 $H ls /DiskA3/boot | grep -q "HOME.EXE.09i" || python3 $H mv /DiskA3/boot/HOME.EXE /DiskA3/boot/HOME.EXE.09i
python3 $H ls /DiskA3/boot | grep -q "^F.*HOME.EXE$" && python3 $H rm /DiskA3/boot/HOME.EXE || true
python3 $H mv /DiskA3/dev/HOME_new.EXE /DiskA3/boot/HOME.EXE
for t in home home_blue; do
  python3 $H ls /DiskA3/home | grep -q "$t.ini.09i" || python3 $H mv /DiskA3/home/$t.ini /DiskA3/home/$t.ini.09i
  python3 $H ls /DiskA3/home | grep -qE "\s$t.ini$" && python3 $H rm /DiskA3/home/$t.ini || true
  python3 $H mv /DiskA3/dev/${t}_new.ini /DiskA3/home/$t.ini
done
python3 $H run '\DiskA3\boot\HOME.EXE'
