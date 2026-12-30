#!/usr/bin/env bash
#
# The room a system update takes (#900), root's half run against stand-ins:
# that the check says how much, that ostree is told to keep back 1 GB before
# anything is fetched, that a download never starts without the room, and
# that every way of running out says so.
#
#   ci/check-update-room.sh [folder holding cabinetos-update]
#
# It runs system_files/usr/libexec/cabinetos-update as it is, with bootc,
# skopeo, ostree, df, unshare and mount replaced by small scripts on PATH. No
# root and no network. Linux only (it reads /proc). Needs jq and flock. The
# console's half, clearing cached games for it, is in --files-test.

set -uo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LIBEXEC="${1:-${ROOT}/system_files/usr/libexec}"
T=$(mktemp -d)
trap 'rm -rf "${T}"' EXIT
mkdir -p "${T}/bin" "${T}/run"
export PATH="${T}/bin:${PATH}" CABINETOS_UPDATE_TEST="${T}" T

# bootc: the download prints what the `ends` file holds and fails, or stages
# the update when there is none. `asked` notes everything, in order.
cat >"${T}/bin/bootc" <<'STUB'
#!/usr/bin/env bash
case "$*" in
    status*)
        jq -n --arg s "$(cat "${T}/staged")" '{status: {
            booted: {image: {version: "1", imageDigest: "sha256:b", image: {image: "ghcr.io/x/y:testing"}},
                     ostree: {checksum: "aaa"}},
            staged: (if $s == "" then null else {image: {version: $s}} end)}}' ;;
    "upgrade --check") printf 'Update available for: docker://ghcr.io/x/y:testing\n  Version: 2\n' ;;
    upgrade*)
        echo fetch >>"${T}/asked"
        [[ -e "${T}/arrives" ]] && cat "${T}/arrives" >>"${T}/have"
        [[ -s "${T}/ends" ]] && { cat "${T}/ends" >&2; exit 1; }
        echo 2 >"${T}/staged" ;;
esac
STUB
cat >"${T}/bin/skopeo" <<'STUB'
#!/usr/bin/env bash
if [[ "$2" == --raw ]]; then [[ -s "${T}/manifest" ]] && cat "${T}/manifest"; exit; fi
echo '{"config": {"Labels": {"org.opencontainers.image.version": "2"}}}'
STUB
cat >"${T}/bin/ostree" <<'STUB'
#!/usr/bin/env bash
case "$*" in
    refs*) cat "${T}/have" ;;
    show*) echo "'{\"config\":{\"size\":0},\"layers\":[{\"size\":4000000000},{\"size\":2000000000}]}'" ;;
    config*" get "*) [[ -s "${T}/kept" ]] && cat "${T}/kept" ;;
    config*" set core.min-free-space-size "*)
        echo "keep back ${*: -1}" >>"${T}/asked"
        echo "${*: -1}" >"${T}/kept" ;;
    *) exit 1 ;;
esac
STUB
cat >"${T}/bin/df" <<'STUB'
#!/usr/bin/env bash
printf 'Avail\n%s\n' "$(cat "${T}/free")"
STUB
# shellcheck disable=SC2016 # the stand-in's own
printf '#!/usr/bin/env bash\n[[ -e "${T}/read-only" ]] && exit 1\nwhile [[ "$1" != -- ]]; do shift; done; shift; exec "$@"\n' >"${T}/bin/unshare"
printf '#!/usr/bin/env bash\n' >"${T}/bin/mount"
chmod +x "${T}"/bin/*

failed=0
is() {  # what, wanted, got
    if [[ "$2" == "$3" ]]; then echo "ok    $1"; else echo "FAIL  $1: wanted '$2', got '$3'"; failed=1; fi
}
# A console with $1 bytes free, offered a 3 GB update of which it has 1 GB.
console() {
    echo "$1" >"${T}/free"
    echo '{"layers":[{"digest":"sha256:a","size":1000000000},{"digest":"sha256:b","size":1500000000},{"digest":"sha256:c","size":500000000}]}' >"${T}/manifest"
    echo sha256_3A_a >"${T}/have"
    : >"${T}/staged"; : >"${T}/asked"; : >"${T}/kept"; : >"${T}/ends"
    rm -f "${T}/run/status" "${T}/arrives" "${T}/read-only"
}
run() { "${LIBEXEC}/cabinetos-update" "$1" >/dev/null 2>"${T}/err"; }
got() { sed -n "s/^$1=//p" "${T}/run/status"; }
asked() { paste -sd, "${T}/asked"; }
SAID="Not enough space. Remove some downloads"
NEEDS=6000000000                      # three times the 2 GB still to fetch
KEEPS=$(( NEEDS + (1 << 30) ))        # and what ostree keeps back

echo "--- how much it takes"
console 0; run check
is "three times what is still to be fetched" "available 2000000000 ${NEEDS}" "$(got state) $(got size) $(got room)"
: >"${T}/manifest"; run check
is "with no size to go by, the whole system's" "available 0 18000000000" "$(got state) $(got size) $(got room)"

echo "--- the download"
console "${KEEPS}"; run check; run download
is "with just the room it is fetched and staged" "ready 2" "$(got state) $(got version)"
is "and ostree was told to keep back 1 GB first" "keep back 1GB,fetch" "$(asked)"
: >"${T}/staged"; : >"${T}/asked"; run check; run download
is "it is told once" "fetch" "$(asked)"
console "${KEEPS}"; : >"${T}/read-only"; run check; run download
is "an update still comes when that could not be written" "ready fetch" "$(got state) $(asked)"
console $(( KEEPS - 1 )); run check; run download
is "one byte short is not started" "failed ${SAID}" "$(got state) $(got reason)"
is "and nothing was fetched" "keep back 1GB" "$(asked)"
is "and it says what to clear for" "${NEEDS}" "$(got room)"

echo "--- a bigger one came out since the check"
console $(( KEEPS - 1 )); echo 'sha256_3A_b' >>"${T}/have"; run check
echo sha256_3A_a >"${T}/have"; run download
is "it is offered at its own size, not refused" "available 2000000000 ${NEEDS}" "$(got state) $(got size) $(got room)"
run download
is "and refused once the console has cleared for it" "failed ${SAID}" "$(got state) $(got reason)"

echo "--- running out partway"
for line in \
    "error: Upgrading: Importing: min-free-space-size 1024MB would be exceeded, at least 13 bytes requested" \
    "error: Upgrading: Insufficient free space (available: 0 bytes required: 166.1 MB)" \
    "error: Upgrading: Unencapsulating base: No space left on device"; do
    console "${KEEPS}"; echo "${line}" >"${T}/ends"; run check; run download
    is "${line##*: }" "failed ${SAID}" "$(got state) $(got reason)"
done
console "${KEEPS}"; echo "error: No space left on device" >"${T}/ends"; echo sha256_3A_b >"${T}/arrives"
run check; run download
is "what came in is not asked for again" "500000000 1500000000" "$(got size) $(got room)"

exit "${failed}"
