#!/usr/bin/env bash
#
# Steam's games in the Library (#908), the half outside the console's own
# program, run against stand-ins: which games are written down, and when Steam
# is asked for one and closed again after it.
#
#   ci/check-steam-games.sh [folder holding cabinetos-steam-games and cabinetos-steam-watch]
#
# It runs both scripts as they are on a made-up Steam folder, with steam and
# pgrep replaced by small scripts. No Steam and no network. The half in the
# console's own program is --steam-games-test.

set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LIBEXEC="${1:-${ROOT}/system_files/usr/libexec}"
T=$(mktemp -d)
trap 'rm -rf "${T}"' EXIT

is() {  # what, wanted, got
    if [[ "$2" == "$3" ]]; then echo "ok    $1"; else echo "FAIL  $1: wanted '$2', got '$3'"; touch "${T}/failed"; fi
}

echo "--- the list"
steam="${T}/home/.local/share/Steam"
drive="${T}/drive/SteamLibrary"
export CABINETOS_STORAGE="${T}/console"
mkdir -p "${steam}/steamapps" "${drive}/steamapps"
printf '"libraryfolders"\n{\n\t"0"\n\t{\n\t\t"path"\t\t"%s"\n\t}\n\t"1"\n\t{\n\t\t"path"\t\t"%s"\n\t}\n}\n' \
    "${steam}" "${drive}" >"${steam}/steamapps/libraryfolders.vdf"
manifest() {  # library, number, name, state flags, size
    printf '"AppState"\n{\n\t"appid"\t\t"%s"\n\t"name"\t\t"%s"\n\t"StateFlags"\t\t"%s"\n\t"SizeOnDisk"\t\t"%s"\n}\n' \
        "$2" "$3" "$4" "$5" >"$1/steamapps/appmanifest_$2.acf"
}
cover() {
    mkdir -p "${steam}/appcache/librarycache/$1/abcdef0123456789abcd"
    printf '\xff\xd8cover' >"${steam}/appcache/librarycache/$1/abcdef0123456789abcd/library_600x900.jpg"
}
list() { HOME="${T}/home" "${LIBEXEC}/cabinetos-steam-games" list >"${T}/said" 2>&1 || touch "${T}/failed"; }
games() { jq -r '[.games[].id] | join(" ")' "${CABINETOS_STORAGE}/steam-games/games.json"; }
of() { jq -r ".games[] | select(.id == $1) | .$2" "${CABINETOS_STORAGE}/steam-games/games.json"; }
covers() { (cd "${CABINETOS_STORAGE}/steam-games/covers" && echo ./*) 2>/dev/null; }

manifest "${steam}" 10 "A game" 4 1000; cover 10
manifest "${steam}" 20 "An update waiting" 6 2000
manifest "${steam}" 25 "An update under way" 1026 2500
manifest "${steam}" 30 "Its first download not done" 1026 0
manifest "${steam}" 40 "Proton 11.0" 4 3000
manifest "${steam}" 41 "Proton Experimental" 4 3000
manifest "${steam}" 42 "Steam Linux Runtime 4.0" 4 3000
manifest "${steam}" 43 "Steamworks Common Redistributables" 4 3000
manifest "${steam}" 44 "Ubisoft Connect Services" 4 3000
manifest "${steam}" 50 "Proton Pulse" 4 4000
printf '"AppState"\n{\n\t"appid"' >"${steam}/steamapps/appmanifest_60.acf"
manifest "${drive}" 70 "On a drive" 4 5000; cover 70
list
is "the games, with no tool, none half downloaded and none that cannot be read" "10 20 25 50 70" "$(games)"
is "one in Steam's own space names no folder" "" "$(of 10 library)"
is "one on a drive names its folder" "${drive}" "$(of 70 library)"
is "its size" 2000 "$(of 20 size)"
is "Steam's small covers are copied" "./10-small.jpg ./70-small.jpg" "$(covers)"
mv "${T}/drive" "${T}/drive-out"; list
is "the drive out: its game stays on the list" "10 20 25 50 70" "$(games)"
mv "${T}/drive-out" "${T}/drive"
rm "${steam}/steamapps/appmanifest_10.acf" "${drive}/steamapps/appmanifest_70.acf"; list
is "a game deleted in Steam goes" "20 25 50" "$(games)"
is "and its cover with it" "./*" "$(covers)"
rm -r "${steam}/steamapps"; list
is "nothing of Steam there: an empty list" "" "$(games)"

# WHAT IS FETCHED, with Steam's two servers played by the few lines below:
# the script's own code runs, and every address it asks is written down.
echo "--- the covers and the pages"
export CABINETOS_STORAGE="${T}/fetching"
kept="${CABINETOS_STORAGE}/steam-games/covers"
mkdir -p "${kept}"
echo '{"games": [{"id": 10, "name": "a", "size": 1, "library": ""}, {"id": 20, "name": "b", "size": 1, "library": ""},
                 {"id": 30, "name": "c", "size": 1, "library": ""}]}' >"${CABINETOS_STORAGE}/steam-games/games.json"
fetching() { python3 -I - "${LIBEXEC}/cabinetos-steam-games" "${T}/addresses" <<'PY' >>"${T}/said" 2>&1 || touch "${T}/failed"; }
import importlib.machinery, importlib.util, io, json, sys, urllib.error, urllib.request
sys.dont_write_bytecode = True
def shot(app, n, host="https://shared.akamai.steamstatic.com"):
    return {"path_thumbnail": f"{host}/store_item_assets/steam/apps/{app}/ss_{n}.600x338.jpg?t=1"}
PAGES = {
    "10": {"success": True, "data": {"release_date": {"date": "Jun 20, 2017"}, "developers": ["A Maker", "Another"],
           "categories": [{"id": 2}, {"id": 22}], "screenshots": [shot(10, n) for n in "abcdef"]}},
    "20": {"success": True, "data": {"release_date": {"date": "Coming soon"}, "developers": [],
           "categories": [{"id": 2}, {"id": 1}],
           "screenshots": [shot(20, "a"), shot(99, "b"), shot("20/../99", "c"), {"path_thumbnail": "file:///etc/passwd"}]}},
    "30": {"success": False},
}
def urlopen(ask, timeout):
    address = ask.full_url
    print(address, file=open(sys.argv[2], "a"))
    if address.startswith("https://store.steampowered.com/api/appdetails?"):
        app = address.rpartition("appids=")[2]
        return io.BytesIO(json.dumps({app: PAGES[app]}).encode())
    if "/30/" in address:
        raise urllib.error.HTTPError(address, 404, "no", {}, None)
    return io.BytesIO(b"\xff\xd8" + address.encode())
urllib.request.urlopen = urlopen
loader = importlib.machinery.SourceFileLoader("games", sys.argv[1])
module = importlib.util.module_from_spec(importlib.util.spec_from_loader("games", loader))
loader.exec_module(module)
sys.exit(module.fetch_missing())
PY
fetching
is "covers, facts, and three screenshots at most" \
    "./10-1.jpg ./10-2.jpg ./10-3.jpg ./10.jpg ./10.json ./20-1.jpg ./20.jpg ./20.json ./30.json ./30.none" \
    "$(cd "${kept}" && echo ./*)"
is "the facts" '{"year": "2017", "maker": "A Maker", "players": "1 player"}' "$(cat "${kept}/10.json")"
is "what the store does not say is left out" '{"year": "", "maker": "", "players": "Multiplayer"}' "$(cat "${kept}/20.json")"
is "a game the store has no page of" '{"year": "", "maker": "", "players": ""}' "$(cat "${kept}/30.json")"
is "the first screenshot, where the advertisement is, is left out" 0 "$(grep -c "10/ss_a" "${T}/addresses")"
is "only Steam's two servers, and only for the games that are here" "" \
    "$(grep -vE '^https://(shared\.steamstatic\.com/store_item_assets/steam/apps/(10|20|30)/[a-z0-9_.]+$|store\.steampowered\.com/api/appdetails\?[a-z_=&,]+=(10|20|30)$)' "${T}/addresses")"
: >"${T}/addresses"; fetching
is "nothing is asked twice" "" "$(cat "${T}/addresses")"
mkdir -p "${steam}/steamapps"; manifest "${steam}" 20 "b" 4 1; list
is "a game deleted in Steam takes its cover, its facts and its screenshots along" \
    "./20-1.jpg ./20.jpg ./20.json" "$(cd "${kept}" && echo ./*)"

echo "--- a game on Steam's command line"
client() { (export CABINETOS_STEAM_GAME="$1"; CLIENTCMD="steam -gamepadui"
            # shellcheck disable=SC1091
            source "${ROOT}/system_files/etc/gamescope-session-plus/sessions.d/steam"; echo "${CLIENTCMD}"); }
is "the game picked" "steam -gamepadui steam://rungameid/10" "$(client 10)"
is "no game, as Switch to Steam" "steam -gamepadui" "$(client "")"
is "never anything but a number" "steam -gamepadui" "$(client "10 -shutdown")"

# STEAM BESIDE THE WATCHER, each case in a folder of its own and all at once:
# the watcher waits seconds on purpose, for a launcher and for the cloud save.
echo "--- the watcher"
mkdir -p "${T}/bin"
cat >"${T}/bin/pgrep" <<'STUB'
#!/usr/bin/env bash
grep -E -- "${*: -1}" "${HOME}/running"
STUB
cat >"${T}/bin/steam" <<'STUB'
#!/usr/bin/env bash
echo "$*" >>"${HOME}/asked"
STUB
chmod +x "${T}/bin/"*
export PATH="${T}/bin:${PATH}" CABINETOS_STEAM_PROGRAM="${T}/bin/steam"

begin() {  # name, what the watcher is given
    export HOME="${T}/$1" CABINETOS_STORAGE="${T}/$1/console"
    logs="${HOME}/.local/share/Steam/logs"
    mkdir -p "${logs}" "${CABINETOS_STORAGE}/steam-games"
    # From the last time Steam ran: none of it counts.
    echo "Game process added : AppID 10 \"x\"" >"${logs}/console_log.txt"
    echo "SteamApp Init - After Login total time 1" >"${logs}/webhelper_js.txt"
    : >"${logs}/cloud_log.txt"; : >"${HOME}/running"; : >"${HOME}/asked"
    timeout 40 "${LIBEXEC}/cabinetos-steam-watch" "${@:2}" >"${HOME}/said" 2>&1 &
    watcher=$!
    sleep 1
}
run_game() { echo "reaper SteamLaunch AppId=$1 -- game" >>"${HOME}/running"; }
end_games() { : >"${HOME}/running"; }
opened() { echo "Game process added : AppID $1 \"x\"" >>"${logs}/console_log.txt"; }
asked() { tr '\n' ';' <"${HOME}/asked"; }
notes() { grep -c "^10 [0-9]*$" "${CABINETOS_STORAGE}/steam-games/played" 2>/dev/null; }

a_game() {
    begin a_game 10
    is "nothing is written down before the game opens" "" "$(notes)"
    run_game 10; opened 10; sleep 1.5
    is "written down as it opens" 1 "$(notes)"
    is "Steam is left alone while it runs" "" "$(asked)"
    end_games; wait "${watcher}"
    is "and closed after it" "-shutdown;" "$(asked)"
    is "written down again as it ends" 2 "$(notes)"
}
set_up_first() {
    begin set_up_first 10
    run_game 10; sleep 1; end_games; sleep 11
    is "a game's own set-up, which runs under its name first, closes nothing" "" "$(asked)"
    kill "${watcher}"
}
launcher() {
    begin launcher 10
    run_game 10; opened 10; sleep 1; end_games; sleep 3; run_game 10; sleep 6
    is "a launcher that ends 3 s before its game starts closes nothing" "" "$(asked)"
    end_games; wait "${watcher}"
    is "and the game's end does" "-shutdown;" "$(asked)"
}
no_internet() {
    begin no_internet 10 ask
    sleep 1
    is "no internet: nothing asked before Steam's home is up" "" "$(asked)"
    echo "SteamApp Init - After Login total time 9" >>"${logs}/webhelper_js.txt"; sleep 2.5
    is "and the game is asked for once it is" "steam://rungameid/10;" "$(asked)"
    kill "${watcher}"
}
its_page() {
    begin its_page 10 page
    is "Open in Steam: nothing asked before Steam's home is up" "" "$(asked)"
    echo "SteamApp Init - After Login total time 9" >>"${logs}/webhelper_js.txt"; wait "${watcher}"
    is "then the game's page is asked for" "steam://nav/games/details/10;" "$(asked)"
    run_game 10; opened 10; sleep 1; end_games; sleep 6
    is "and Steam stays open after a game played from there" "steam://nav/games/details/10;" "$(asked)"
}
new_log() {
    begin new_log 10
    echo "Game process added : AppID 10 " >"${logs}/console_log.txt"; run_game 10; sleep 1.5
    is "a log Steam started again is read from its start" 1 "$(notes)"
    kill "${watcher}"
}
another() {
    begin another 10
    run_game 10; opened 10; sleep 1; end_games; run_game 99; wait "${watcher}"
    is "another game running leaves Steam open" "" "$(asked)"
}
never_opens() {
    begin never_opens 10
    opened 100; sleep 8
    is "a game that never opens, with another's number like it, leaves Steam open" "" "$(asked)"
    is "and is not written down" "" "$(notes)"
    kill "${watcher}"
}
for one in a_game set_up_first launcher no_internet its_page new_log another never_opens; do
    ( "${one}" ) >"${T}/${one}.said" 2>/dev/null &
    cases+=("$!")
done
wait "${cases[@]}"
cat "${T}"/*.said

[[ ! -e "${T}/failed" ]] || { echo "FAILED"; exit 1; }
echo "all of it holds"
