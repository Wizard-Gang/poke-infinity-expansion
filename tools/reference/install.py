"""Install only the comparison script and a daily user job."""
import plistlib
from pathlib import Path
import shutil
import sys

library = Path.home() / "Library"
state = library / "Application Support/pokeinfinity/reference-sync"
state.mkdir(mode=0o700, parents=True, exist_ok=True)
script = state / "sync.py"
shutil.copyfile(Path(__file__).with_name("sync.py"), script)
label = "ai.wizardgang.reference-sync"
args = ["/usr/bin/python3", "-I", str(script)]
if sys.argv[1:] == ["--advance"]:
    args.append("--advance")
job = dict(Label=label, ProgramArguments=args,
           StartCalendarInterval=dict(Hour=5, Minute=17),
           StandardOutPath=str(state / "sync.log"),
           StandardErrorPath=str(state / "error.log"))
(library / "LaunchAgents" / (label + ".plist")).write_bytes(plistlib.dumps(job))
