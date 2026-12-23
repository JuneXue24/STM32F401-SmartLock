#!/usr/bin/env python3
"""SmartLock Phase 03.3 host console. Python standard library only."""
import argparse
import contextlib
import datetime as dt
import fcntl
import hashlib
import json
import os
from pathlib import Path
import queue
import re
import signal
import shutil
import subprocess
import sys
import threading
import time
import uuid

ROOT = Path(__file__).resolve().parent.parent
BASE = ROOT / 'build-console'
PROJECT = ROOT / 'project'
HEX = PROJECT / 'Objects/stm32f041.hex'
AXF = PROJECT / 'Objects/stm32f041.axf'
ACTIVE = BASE / 'active.json'
PENDING = BASE / 'pending.json'
PRL = '/usr/local/bin/prlctl'
WIN_ROOT = r'C:\Mac\Home\Developer\SmartDoorLock\STM32F401_SmartDoorLock'
VM = 'Windows 11'
TIMEOUT = 335
COLORS = {'ok':32,'error':31,'warn':33,'info':34,'step':36,'detail':90}
COLOR = sys.stdout.isatty() and 'NO_COLOR' not in os.environ
ID = re.compile(r'^[0-9a-f]{32}$')
DIAG = re.compile(r'^\s*(.+?)\((\d+)(?:,\d+)?\)\s*:\s*(fatal error|error|warning)\s*:\s*(.*)$', re.I)

class BuildError(RuntimeError):
    pass

def out(msg, style=None):
    msg = str(msg)
    # Never interpret escape/control sequences from external logs.
    msg = ''.join(c if c >= ' ' or c in '\t' else '?' for c in msg)
    if COLOR and style in COLORS:
        msg = f'\033[{COLORS[style]}m{msg}\033[0m'
    print(msg, flush=True)

def read_json(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))

def atomic_json(path, obj):
    temp = path.with_name(path.name + '.' + uuid.uuid4().hex + '.tmp')
    with temp.open('w', encoding='utf-8') as f:
        json.dump(obj, f, ensure_ascii=False)
        f.flush()
        os.fsync(f.fileno())
    os.replace(temp, path)

def decode(b):
    if b.startswith((b'\xff\xfe', b'\xfe\xff')):
        return b.decode('utf-16', errors='replace')
    for enc in ('utf-8-sig', 'gb18030'):
        try:
            return b.decode(enc)
        except UnicodeDecodeError:
            pass
    return b.decode('gb18030', errors='replace')

def digest(path):
    with path.open('rb') as f:
        h = hashlib.sha256()
        for chunk in iter(lambda: f.read(1024*1024), b''):
            h.update(chunk)
    return h.hexdigest()

def session_path(s):
    if not isinstance(s, str) or not ID.fullmatch(s):
        raise BuildError('Invalid session id')
    return BASE / 'sessions' / s

def job_path(s, j):
    if not isinstance(j, str) or not ID.fullmatch(j):
        raise BuildError('Invalid job id')
    return session_path(s) / 'jobs' / j

@contextlib.contextmanager
def exclusive():
    BASE.mkdir(exist_ok=True)
    with (BASE/'host.lock').open('a') as f:
        try:
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise BuildError('另一个构建 / 烧录任务正在运行。')
        yield

def result_for(job, s, j, mode):
    if not (job/'done.txt').is_file():
        return None
    try:
        r = read_json(job/'result.json')
    except (OSError, ValueError):
        return None
    if r.get('schema') != 1 or (r.get('session'),r.get('job'),r.get('mode')) != (s,j,mode) or type(r.get('ok')) is not bool or type(r.get('unsafe')) is not bool:
        raise BuildError('Build receipt mismatch; refusing to flash')
    return r

def settle_pending():
    if not PENDING.exists():
        return
    p = read_json(PENDING)
    job = job_path(p['session'], p['job'])
    r = result_for(job,p['session'],p['job'],p['mode'])
    if r is None and (job.parent.parent/'stopped.txt').exists() and not (job/'started.txt').exists():
        PENDING.unlink()
        out('旧 Worker 已退出且任务未启动；已清除等待状态。','warn')
        return
    if r is None or r['unsafe']:
        raise BuildError(f'上一任务尚未确认安全结束，禁止新构建和烧录。检查 {job}；见 README 恢复流程。')
    PENDING.unlink()
    out('上一任务已结束；不会补做之前的烧录。','warn')

def active_dir():
    if not ACTIVE.exists():
        return None
    return session_path(read_json(ACTIVE)['session'])

def ready(d):
    if not d or (d/'stopped.txt').exists() or (d/'worker-error.txt').exists():
        return False
    try:
        return (d/'ready.txt').read_text().strip() == d.name and abs(time.time()-(d/'heartbeat.txt').stat().st_mtime) < 6
    except OSError:
        return False

def make_session():
    s=uuid.uuid4().hex
    d=session_path(s)
    (d/'jobs').mkdir(parents=True)
    atomic_json(ACTIVE, {'session':s})
    return d

def ensure_worker():
    d = active_dir()
    # Give a just-finished worker time to refresh its heartbeat.
    if d and not (d/'stopped.txt').exists():
        deadline = time.monotonic()+2
        while time.monotonic() < deadline:
            if ready(d):
                return d, 'warm'
            time.sleep(.1)
    d=make_session(); s=d.name
    out('启动 Windows 常驻构建 Worker…','step')
    cmd = [PRL,'exec',VM,'--current-user','powershell.exe','-NoProfile','-NonInteractive','-ExecutionPolicy','RemoteSigned','-File',WIN_ROOT+r'\scripts\keil-worker-start.ps1','-Session',s]
    try:
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=25)
    except subprocess.TimeoutExpired as e:
        raise BuildError('Worker 启动调用超时；不提交构建任务。') from e
    if p.returncode:
        out(decode(p.stdout),'error')
        raise BuildError('Worker launcher failed')
    deadline = time.monotonic()+20
    while time.monotonic() < deadline:
        if ready(d):
            return d, 'cold'
        if (d/'worker-error.txt').exists() or (d/'stopped.txt').exists():
            break
        time.sleep(.1)
    raise BuildError(f'Worker 未就绪；检查 {d}/worker-error.txt 和 worker.stderr.log。')

def normalize_path(raw):
    p = raw.strip().strip('"').replace('\\','/')
    winroot = WIN_ROOT.replace('\\','/')
    if p.lower().startswith(winroot.lower()+'/'):
        return str(ROOT / p[len(winroot)+1:])
    if re.match(r'^[A-Za-z]:/',p) or p.startswith('//'):
        return None
    return str((PROJECT / p).resolve())

def show_log_line(line):
    line = line.strip('\r\n\ufeff')
    if not line.strip():
        return
    m = DIAG.match(line)
    if m:
        path = normalize_path(m[1])
        severity = 'warning' if m[3].lower() == 'warning' else 'error'
        if path and '|' not in path:
            # Optional outer ANSI sequences are accepted by the supplied matcher.
            out(f'KEIL_DIAG|{path}|{m[2]}|{severity}|{m[4]}', 'warn' if severity=='warning' else 'error')
        else:
            out(line, 'warn' if severity=='warning' else 'error')
        return
    low = line.lower()
    if re.match(r'^\s*(compiling|assembling|linking|fromelf|creating hex file)\b', low):
        out('  '+line,'step')
    elif 'error:' in low or 'error #' in low:
        out('  '+line,'error')
    elif 'warning:' in low:
        out('  '+line,'warn')
    else:
        out('  '+line,'detail')

class LogFollower:
    def __init__(self, path):
        self.path=path; self.n=0; self.stamp=None
    def poll(self, final=False):
        try:
            st=self.path.stat(); stamp=(st.st_size,st.st_mtime_ns)
            if not final and stamp==self.stamp:
                return
            txt=decode(self.path.read_bytes())
        except OSError:
            return
        self.stamp=stamp
        lines=txt.splitlines()
        if not final and txt and not txt.endswith(('\n','\r')):
            lines=lines[:-1]
        if len(lines)<self.n:
            self.n=0
            out('日志文件被重写；重新读取。','warn')
        for line in lines[self.n:]:
            show_log_line(line)
        self.n=len(lines)

def summary(r):
    out('━━━ BUILD SUMMARY ━━━','info')
    out(f"Target: {r.get('target') or 'N/A'}  |  Keil exit: {r.get('keil_exit')}",'detail')
    for k,label in [('errors','Errors'),('warnings','Warnings')]:
        value=r.get(k)
        out(f'{label:10} {value if value is not None else "N/A"}', 'error' if k=='errors' and value else 'warn' if k=='warnings' and value else 'ok' if value==0 else 'detail')
    for k,label in [('prepare_s','Prepare'),('keil_s','Keil process'),('verify_s','Guest verify'),('worker_s','Worker total')]:
        if isinstance(r.get(k),(int,float)):
            out(f'{label:14} {r[k]:.3f} s','detail')
    if r.get('keil_reported'):
        out(f"Keil log time  {r['keil_reported']}",'detail')
    m=r.get('memory')
    if isinstance(m,dict) and all(isinstance(m.get(k),int) for k in ('code','ro','rw','zi')):
        for label,used,cap in [('Flash',m['code']+m['ro']+m['rw'],512*1024),('SRAM',m['rw']+m['zi'],96*1024)]:
            pct=used/cap*100
            out(f'{label:10} {used:,} / {cap:,} B ({pct:.2f}%)','warn' if pct>90 else 'info')
        if not r.get('fresh'):
            out('内存统计沿用已验证的同一固件（无修改构建）。','detail')
    else:
        out('Flash / SRAM: N/A（本次无链接统计）','detail')
    if r.get('hex_size') is not None:
        out(f"HEX 文件: {r['hex_size']:,} B（非 Flash 实际占用）",'detail')

def build(mode, hist):
    t=time.monotonic()
    d,warm=ensure_worker()
    hist['worker_startup_s']=round(time.monotonic()-t,3); hist['worker_mode']=warm
    out(f'Worker: {warm} | {hist["worker_startup_s"]:.3f} s','ok')
    j=uuid.uuid4().hex; s=d.name; job=job_path(s,j); job.mkdir()
    hist['job']=str(job.relative_to(ROOT))
    q={'session':s,'job':j,'mode':mode}
    atomic_json(PENDING,q)
    t=time.monotonic(); atomic_json(job/'request.json',q)
    follower=LogFollower(job/'keil.log'); last=''; began=None
    while time.monotonic()-t<TIMEOUT:
        if began is None and (job/'started.txt').exists():
            began=time.monotonic(); hist['dispatch_s']=round(began-t,3)
        try:
            phase=(job/'phase.txt').read_text().strip()
            if phase and phase!=last:
                out('━━ '+{'prepare':'准备','compile':'Keil 编译','verify':'固件验证'}.get(phase,phase)+' ━━','info'); last=phase
        except OSError:
            pass
        follower.poll()
        r=result_for(job,s,j,mode)
        if r is not None:
            break
        if (d/'stopped.txt').exists():
            raise BuildError('Worker stopped before receipt; pending retained')
        time.sleep(.15)
    else:
        raise BuildError('等待构建超时（335s）；保留 pending，禁止自动烧录。')
    follower.poll(final=True)
    hist['request_s']=round(time.monotonic()-t,3); hist['build']=r
    if (job/'keil.log').is_file():
        # Latest raw log, preserved byte-for-byte; individual job remains archived.
        tmp=PROJECT/'keil-build.latest.tmp'
        shutil.copyfile(job/'keil.log',tmp); os.replace(tmp,PROJECT/'keil-build.log')
    summary(r)
    out(f'完整日志: {job / "keil.log"}','detail')
    if r['unsafe']:
        raise BuildError(r.get('error') or 'Unsafe worker result')
    if not r['ok']:
        PENDING.unlink()
        raise BuildError(r.get('error') or 'Keil build failed')
    t=time.monotonic()
    if r.get('errors') != 0 or r.get('keil_exit') not in (0,1) or not HEX.is_file() or not AXF.is_file() or HEX.stat().st_size<=0 or AXF.stat().st_size<=0 or digest(HEX).lower()!=str(r.get('hex')).lower() or digest(AXF).lower()!=str(r.get('axf')).lower():
        raise BuildError('Mac 固件与本次 Windows 构建回执不一致；禁止烧录')
    hist['host_verify_s']=round(time.monotonic()-t,3)
    out(f"Dispatch: {hist.get('dispatch_s', 'N/A')} s | request: {hist['request_s']:.3f} s | host SHA-256: {hist['host_verify_s']:.3f} s",'detail')
    PENDING.unlink()
    out('✓ '+('新固件通过双端 SHA-256 校验' if r.get('fresh') else '无需重新编译；已有 HEX / AXF 已验证'),'ok')
    out('KEIL_BUILD_OK','ok')
    return r

def flash(action,hist,receipt=None):
    t=time.monotonic()
    if action!='detect':
        if not HEX.is_file() or HEX.stat().st_size<=0:
            raise BuildError('HEX 不存在或为空')
        if receipt and digest(HEX).lower()!=receipt['hex'].lower():
            raise BuildError('HEX 在烧录前发生变化')
        if not receipt:
            out('直接烧录已有 HEX，不进行源码新旧检查。','warn')
    exe=shutil.which('openocd')
    if not exe:
        raise BuildError('找不到 openocd；检查 VS Code PATH')
    cmd=[exe,'-f','interface/stlink.cfg','-f','target/stm32f4x.cfg','-c','adapter speed 100']
    cmd+=['-c','init','-c','targets','-c','flash info 0','-c','shutdown'] if action=='detect' else ['-c','program {project/Objects/stm32f041.hex} verify reset exit']
    path=BASE/'flash'/f'{uuid.uuid4().hex}.log'; path.parent.mkdir(exist_ok=True)
    hist['flash_log']=str(path.relative_to(ROOT)); out('━━ OPENOCD / '+action.upper()+' ━━','info')
    p=subprocess.Popen(cmd,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,start_new_session=True)
    q=queue.Queue(); lines=[]
    def reader():
        try:
            for b in iter(p.stdout.readline,b''):
                q.put(b)
        finally:
            q.put(None)
    threading.Thread(target=reader,daemon=True).start()
    try:
        with path.open('wb') as f:
            end=False
            while not end:
                if time.monotonic()-t>120:
                    raise BuildError('OpenOCD timeout (120s)')
                try:
                    b=q.get(timeout=.2)
                except queue.Empty:
                    continue
                if b is None:
                    end=True; continue
                f.write(b); f.flush(); line=decode(b).strip(); lines.append(line)
                low=line.lower()
                if 'error:' in low or 'failed' in low:
                    out(line,'error')
                elif any(x in low for x in ('programming finished','verified ok','resetting target')):
                    out('✓ '+line,'ok')
                elif any(x in low for x in ('target voltage','cortex-m','stlink','programming started','verify started','flash size')):
                    out(line,'info')
                elif 'unable to match' in low or 'warn' in low:
                    out(line,'warn')
                else:
                    out(line,'detail')
            rc=p.wait(timeout=max(.1,120-(time.monotonic()-t)))
    finally:
        if p.poll() is None:
            with contextlib.suppress(ProcessLookupError): os.killpg(p.pid,signal.SIGTERM)
            try: p.wait(timeout=3)
            except subprocess.TimeoutExpired:
                with contextlib.suppress(ProcessLookupError): os.killpg(p.pid,signal.SIGKILL)
                p.wait()
        p.stdout.close()
    hist['flash_s']=round(time.monotonic()-t,3); hist['openocd_exit']=rc
    txt='\n'.join(lines)
    if rc or (action!='detect' and not all(x in txt for x in ('Programming Finished','Verified OK','Resetting Target'))):
        raise BuildError('OpenOCD 退出或校验/复位标志异常；不宣告成功')
    out('✓ '+('硬件检测完成' if action=='detect' else '烧录、校验、复位完成'),'ok')

def worker_stop():
    d=active_dir()
    if not d or (d/'stopped.txt').exists():
        out('Worker already stopped / not started','detail'); return
    (d/'stop.txt').write_text('stop',encoding='ascii')
    until=time.monotonic()+8
    while time.monotonic()<until:
        if (d/'stopped.txt').exists():
            out('Worker stopped','ok'); return
        time.sleep(.2)
    raise BuildError('Worker 未确认退出；不要覆盖脚本或启动 Keil GUI，先在 Windows 检查。')

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('action',nargs='?',default='build',choices=['detect','build','rebuild','flash','build-flash','rebuild-flash','worker-start','worker-status','worker-stop','worker-prepare']); a=ap.parse_args().action
    hist={'time':dt.datetime.now(dt.timezone.utc).isoformat(),'action':a,'ok':False}; t=time.monotonic()
    try:
        with exclusive():
            if a=='worker-status':
                d=active_dir(); out(f'Worker: {"ready" if ready(d) else "not ready"} | {d}', 'info'); out(f'Pending: {PENDING.exists()}','detail'); return 0
            settle_pending()
            if a=='worker-stop': worker_stop(); return 0
            if a=='worker-start': d,mode=ensure_worker(); out(f'Worker {mode}: {d}','ok'); return 0
            if a=='worker-prepare':
                if ready(active_dir()): raise BuildError('已有可用 Worker；无需手动启动。')
                d=make_session()
                out('在已登录的 Windows PowerShell 中运行以下命令，保持窗口打开：','info')
                out('powershell.exe -NoProfile -NonInteractive -ExecutionPolicy RemoteSigned -File "'+WIN_ROOT+r'\scripts\keil-worker.ps1'+'" -Session '+d.name)
                return 0
            out('━━━━━━━━ STM32 SMARTLOCK / '+a.upper()+' ━━━━━━━━','info')
            try:
                r=build(a.split('-')[0],hist) if a.startswith(('build','rebuild')) else None
                if a in ('detect','flash','build-flash','rebuild-flash'):
                    flash('detect' if a=='detect' else 'flash',hist,r)
                hist['ok']=True
                out('✓ '+a.upper()+' SUCCESS','ok')
                return 0
            except (Exception,KeyboardInterrupt) as e:
                hist['error']=str(e) or 'Cancelled'
                out('✗ '+a.upper()+' FAILED: '+hist['error'],'error')
                if a.endswith('-flash') and 'flash_log' not in hist: out('FLASH SKIPPED — 未执行自动烧录','warn')
                return 1
            finally:
                hist['total_s']=round(time.monotonic()-t,3)
                out(f'总耗时 {hist["total_s"]:.3f} s | 历史: build-console/history.jsonl','info')
                try:
                    with (BASE/'history.jsonl').open('a',encoding='utf-8') as f: f.write(json.dumps(hist,ensure_ascii=False)+'\n')
                except OSError as e: out(f'历史写入失败: {e}','warn')
    except (Exception,KeyboardInterrupt) as e:
        out('✗ '+(str(e) or 'Cancelled'),'error'); return 1

if __name__=='__main__':
    # VS Code may terminate a task with SIGTERM rather than Ctrl-C.
    signal.signal(signal.SIGTERM, lambda *_: (_ for _ in ()).throw(KeyboardInterrupt()))
    sys.exit(main())
