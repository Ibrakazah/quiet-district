"""Бригада Grok: python3 Tools/crew.py задачи.json [сколько сразу]. Каждая задача работает в своей копии кода, сюда ничего не пишет.
Задача: {"id","ask","edit":bool,"files":[что можно менять],"check":"команда"}. Итог: .crew/<id>/{ответ.txt,правки.diff,итог.json}; забирает правки планировщик, после чтения."""
import json, os, re, subprocess, sys, time, shutil, concurrent.futures as cf
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); W = R + '/.crew'; G = os.path.expanduser('~/.local/bin/grok'); PARTS = ['Source', 'Tools', 'Tests', 'Config', 'README.md', 'Content/Data'] + ['City/map/build_city.py', 'City/map/textures.py'] + ['City/godot/tools/%s.py' % q for q in ('build_hq', 'dry', 'town', 'detail', 'level2', 'level3')]
ENV = {k: v for k, v in os.environ.items() if k in ('PATH', 'HOME', 'LANG', 'TMPDIR', 'USER', 'SHELL')} # без чужих ключей; XAI_API_KEY намеренно не передаётся: только подписка
RULES = ('Работаешь в копии игры на Unreal, меняй только файлы: {f}. Не запускай игру, Unreal, Blender и Godot, не открывай окна, не выходи в сеть, ничего не ставь и не удаляй. '
         'Код плотный, в стиле соседних строк, комментарии по-русски, -Wshadow считается ошибкой. Из команд разрешены только ровно такие: bash Tests/one.sh имя, bash Tests/town.sh, bash Tests/run.sh, python3 City/godot/tools/dry.py имя. Не проси подтверждений, доведи до конца сам. В конце коротко: что сделано, что не проверено.')
def run(cmd, cwd, t, **k): return subprocess.run(cmd, cwd=cwd, timeout=t, capture_output=True, text=True, env=dict(ENV, TMPDIR=cwd + '/.tmp') if cwd.endswith('/work') else ENV, stdin=subprocess.DEVNULL, **k)
def job(j):
    assert re.fullmatch(r'[a-z0-9_-]+', j['id']), j['id']; t0 = time.time(); d = f"{W}/{j['id']}"; shutil.rmtree(d, ignore_errors=True); w = d + '/work'; os.makedirs(w + '/.tmp'); r = dict(id=j['id'], ok=False)
    for p in PARTS:
        if os.path.exists(f'{R}/{p}'): os.makedirs(os.path.dirname(f'{w}/{p}'), exist_ok=True); run(['cp', '-cR', f'{R}/{p}', f'{w}/{p}'], R, 120)
    g = ['git', '-c', 'user.name=crew', '-c', 'user.email=crew@localhost', '-c', 'core.quotepath=off']; run(g + ['init', '-q'], w, 60); open(w + '/.git/info/exclude', 'a').write('.tmp/\n'); run(g + ['add', '-A'], w, 120); run(g + ['commit', '-qm', 'base'], w, 120)
    ed = j.get('edit'); cmd = [G, '-m', j.get('model', 'grok-4.7'), '-p', j['ask'], '--rules', RULES.format(f=', '.join(j.get('files', [])) if ed else 'никакие, только чтение'), '--cwd', w, '--sandbox', 'workspace' if ed else 'read-only', '--permission-mode', 'acceptEdits' if ed else 'dontAsk',
        '--disable-web-search', '--no-subagents', '--no-memory', '--max-turns', str(j.get('turns', 40)), '--output-format', 'plain'] + ['--allow', 'Read', '--allow', 'Grep', '--allow', 'Glob'] + (['--allow', 'Edit', '--allow', 'Write', '--allow', 'Bash(bash Tests/one.sh *)', '--allow', 'Bash(bash Tests/town.sh)', '--allow', 'Bash(bash Tests/run.sh)', '--allow', 'Bash(python3 City/godot/tools/dry.py *)', '--deny', 'Edit(City/godot/tools/dry.py)', '--deny', 'Edit(Tests/*.sh)', '--deny', 'Write(Tests/*.sh)'] if ed else [])
    try: p = run(cmd, w, j.get('time', 1200)); open(d + '/ответ.txt', 'w').write(p.stdout + ('\n--- ошибки\n' + p.stderr if p.stderr.strip() else '')); r['code'] = p.returncode
    except subprocess.TimeoutExpired: r['code'] = 'время вышло'
    run(g + ['add', '-A'], w, 120); r['files'] = [f for f in run(g + ['diff', '--cached', '--name-only'], w, 60).stdout.split('\n') if f]; open(d + '/правки.diff', 'w').write(run(g + ['diff', '--cached'], w, 60).stdout)
    r['alien'] = [f for f in r['files'] if f not in j.get('files', [])]
    if r['code'] == 0 and j.get('check') and not r['alien']: c = run(['bash', '-c', j['check']], w, 600); r['check'] = c.returncode; r['tail'] = (c.stdout + c.stderr)[-600:]
    r['ok'] = r['code'] == 0 and not r['alien'] and r.get('check', 0) == 0; r['sec'] = round(time.time() - t0); json.dump(r, open(d + '/итог.json', 'w'), ensure_ascii=False, indent=1); print('ГОТОВО' if r['ok'] else 'ПЛОХО ', json.dumps(r, ensure_ascii=False)[:400], flush=True); return r
if __name__ == '__main__':
    if 'not authenticated' in (lambda p: p.stdout + p.stderr)(run([G, 'models'], R, 60)): sys.exit('Grok: вход не выполнен, нужен grok login')
    J = json.load(open(sys.argv[1])); n = int(sys.argv[2]) if len(sys.argv) > 2 else 4; t = time.time(); assert len({j['id'] for j in J}) == len(J)
    with cf.ThreadPoolExecutor(n) as x: rs = list(x.map(job, J))
    print(f"задач {len(rs)}, годных {sum(r['ok'] for r in rs)}, за {time.time() - t:.0f} с, сразу {n}")
