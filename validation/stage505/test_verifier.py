from pathlib import Path
import tempfile
from verify_integrated import verify

# Simulate CTest's truncated JUnit successful-test system-out.
xml='<testsuite><testcase name="physical_bridge_saturated_stair_access_tests" status="run"><system-out>early output only</system-out></testcase></testsuite>'
markers=[
"485: STAIR_INTEGRATED_ADMISSION elapsed=181 warm=PASS cold=PASS fault_retry=PASS journal_silent=PASS",
"485: STAIR_EXTERNAL_SUFFIX elapsed=200 commands=2 ordered_intent=PASS",
"485: STAIR_PAUSED_REPLAY endpoint_rejection=PASS interior_api=PASS checkpoint=PASS",
"485: saturated bottom-up physical access PASS ticks=496",
"485: STAIR_INTEGRATED_REPLAY elapsed=496 suffix_commands=2 original_and_recovered=PASS"]
with tempfile.TemporaryDirectory() as d:
    x=Path(d)/"test.xml";l=Path(d)/"run.log"
    def trial(doc, lines, expected):
        x.write_text(doc);l.write_text("\n".join(lines)+"\n",encoding="utf-8")
        try: verify(x,l)
        except ValueError:
            assert not expected
        else: assert expected
    trial(xml,markers,True)
    trial(xml,markers[:-1],False)
    trial(xml,[m for m in markers if "STAIR_PAUSED_REPLAY" not in m],False)
    trial(xml,markers+[markers[-1]],False)
    trial(xml,markers[:-1]+[markers[-1].replace("commands=2","commands=0")],False)
    trial(xml,markers[:-1]+[markers[-1].replace("elapsed=496","elapsed=497")],False)
    trial(xml,[markers[1],markers[0],*markers[2:]],False)
    trial(xml,markers[:-1]+[markers[-1].replace("485:","486:")],False)
    trial(xml.replace("</testcase>","<failure/></testcase>"),markers,False)
    trial(xml.replace('status="run"','status="notrun"'),markers,False)
    trial(xml,[m.split(": ",1)[1] for m in markers],False)
print("PASS evidence verifier regression 11/11")
