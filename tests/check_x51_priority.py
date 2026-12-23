"""Check the linked X51 build for Timer2 preemption of USB."""
from pathlib import Path
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "utils"))
import check_interrupts as irq

prefix = Path(sys.argv[1])
asm = prefix.with_suffix(".ihx.p")
calls = irq.call_graph(str(asm))
timer = irq.reachable(calls, {"_systick_interrupt_handler"})
usb = irq.reachable(calls, {"_usb_interrupt_handler"})
assert "_tick_dispatch" in timer and "_usb_irq_dispatch" in usb
slots, unresolved = irq.overlay_slots(str(prefix.with_suffix(".map")))
assert not unresolved, unresolved
for address, owners in slots.items():
    if (owners & timer) - irq.SAFE and (owners & usb) - irq.SAFE:
        raise AssertionError((address, owners))
print("Timer2/USB overlay check passed; common functions:", sorted(timer & usb))
code = (asm / "systick.asm").read_text().split("_systick_init:", 1)[1].split("ret\n", 1)[0]
code = "\n".join(line.split(";")[0] for line in code.splitlines())
assert re.search(r"setb\s+_PT2L", code), "Timer2 priority not raised"
assert re.search(r"anl\s+_IPH1,\s*#0xdf", code, re.I)
assert re.search(r"anl\s+_IPL1,\s*#0xdf", code, re.I)
print("Timer2 above USB in generated initialization")
