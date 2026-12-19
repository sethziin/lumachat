"""Exercise the actual Windows mutex/event across processes and EXE copies."""
from pathlib import Path
import subprocess,time,shutil,hashlib,os
root=Path(__file__).resolve().parents[1]
exe=root/'build/LumaChat.exe'; folder=root/'build/single-instance-tests';folder.mkdir(exist_ok=True)
copy=folder/'Luma-copy.exe';shutil.copyfile(exe,copy)
settings=Path(os.environ['LOCALAPPDATA'])/'LumaChat/settings.ini'
before=settings.read_bytes() if settings.exists() else None
processes=[];results=[]
def passed(message):results.append('PASS '+message);print(results[-1],flush=True)
def launch(path=exe):
    process=subprocess.Popen([str(path),'--single-instance-test','--sandbox'],cwd=folder)
    processes.append(process);return process
def wait_for(predicate,timeout=10):
    end=time.monotonic()+timeout
    while time.monotonic()<end:
        try:
            value=predicate()
            if value:return value
        except (OSError,ValueError):pass
        time.sleep(.05)
    raise AssertionError('single-instance condition timed out')
def log():return (folder/'LumaChat-test.log').read_text(encoding='utf-8')
try:
    owner=launch();wait_for(lambda:'INSTANCE_TEST_HIDDEN' in log())
    passed('Owner can remain hidden in the tray')
    duplicate=launch(copy);assert duplicate.wait(timeout=5)==0
    wait_for(lambda:'INSTANCE_RESTORED' in log())
    assert owner.poll() is None
    passed('Opening a different EXE copy exits and restores the hidden owner')
    burst=[launch(copy if i%2 else exe) for i in range(8)]
    assert all(p.wait(timeout=5)==0 for p in burst) and owner.poll() is None
    assert log().count('INSTANCE_TEST_OWNER')==1
    passed('Eight repeated launches retain exactly one running instance')
    owner.terminate();owner.wait(timeout=5)
    replacement=launch();wait_for(lambda:f'INSTANCE_TEST_OWNER pid={replacement.pid}' in log())
    passed('Terminated owner releases its lock and allows reopening')
    replacement.terminate();replacement.wait(timeout=5)
    batch=[launch(copy if i%2 else exe) for i in range(8)]
    wait_for(lambda:sum(p.poll() is None for p in batch)==1)
    survivor=next(p for p in batch if p.poll() is None)
    wait_for(lambda:f'INSTANCE_TEST_OWNER pid={survivor.pid}' in log())
    assert all(p is survivor or p.wait(timeout=5)==0 for p in batch)
    passed('Eight simultaneous cold starts elect exactly one owner')
    assert survivor.wait(timeout=20)==0
    reopened=launch();wait_for(lambda:f'INSTANCE_TEST_OWNER pid={reopened.pid}' in log())
    passed('Clean shutdown releases its lock and permits a new owner')
    assert (settings.read_bytes() if settings.exists() else None)==before
    passed('Production configuration remains byte-for-byte unchanged')
finally:
    for process in processes:
        if process.poll() is None:process.terminate()
    for process in processes:process.wait(timeout=5)
(folder/'results.log').write_text('\n'.join(results)+'\n',encoding='utf-8')
(folder/'binary.sha256').write_text(hashlib.sha256(exe.read_bytes()).hexdigest(),encoding='ascii')
