#!/usr/bin/env bash
# mayhem/test.sh — run upstream's own gtest runners for every module a harness fuzzes (built by mayhem/build.sh with
# upstream's Release flags; mayhem/CMakeLists.txt lists the sources and the one file left out): pj_datastore's full
# PJ_DATASTORE_TESTS list and its concurrency tests, pj_scene2D's JPEG/PNG codecs, pj_scene3D's URDF parser and package
# resolver, pj_marketplace's content manifest and artifact store (the archive extraction policy), pj_app's layout XML
# and fanout config, pj_scripting's Luau engine, sandbox and watchdog,
# and its whole-series marker engine. Known-value assertions throughout.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
SRC="${SRC:-/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

export QT_QPA_PLATFORM=offscreen
out="$SRC/mayhem/out/tests"
runners=(pj_datastore_tests engine_concurrency_test engine_thread_safety_test pj_scene2d_codec_tests pj_urdf_tests
         pj_content_manifest_tests pj_artifact_store_tests pj_layout_xml_tests pj_luau_tests marker_engine_test)
tmp="$(mktemp -d)"
T=0 F=0 S=0
for r in "${runners[@]}"; do
  if [ ! -x "$out/$r" ]; then
    echo "test.sh: $out/$r missing — mayhem/build.sh did not build it" >&2
    F=$(( F + 1 )); continue
  fi
  xml="$tmp/$r.xml"
  "$out/$r" --gtest_output="xml:$xml" > >(tail -n 15) 2>&1
  rc=$?
  if [ ! -s "$xml" ]; then
    echo "test.sh: $r wrote no gtest report (exit $rc)" >&2
    F=$(( F + 1 )); continue
  fi
  read -r tests failures skipped < <(python3 - "$xml" <<'PY'
import sys, xml.etree.ElementTree as ET
r = ET.parse(sys.argv[1]).getroot()
g = lambda k: int(r.get(k, 0))
skipped = sum(1 for c in r.iter("testcase") if c.find("skipped") is not None)
print(g("tests"), g("failures") + g("errors"), skipped)
PY
)
  [ "$tests" -gt 0 ] || failures=$(( failures + 1 ))
  [ "$rc" -eq 0 ] || [ "$failures" -gt 0 ] || failures=1
  echo "test.sh: $r: $tests tests, $failures failed, $skipped skipped"
  T=$(( T + tests )); F=$(( F + failures )); S=$(( S + skipped ))
done
passed=$(( T - F - S ))
[ "$passed" -ge 0 ] || passed=0
emit_ctrf gtest "$passed" "$F" "$S"
