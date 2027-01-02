# talks to Fab through the editor's own toolset (Epic's FabToolset), in a running editor: sh unreal/tools/fab.sh calls.json
#   calls.json: [["SearchFabListings", {"Keywords": ".."}], ...]; answers go to Export/fab/answers.json, then the editor closes after `stay` seconds
import unreal, json, os, time
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/Export/fab/'; J = json.load(open(R + 'calls.json', encoding='utf8')); todo = list(J['calls']); out = []; st = {'now': None, 't': time.time() + J.get('wait', 8), 'end': None}
T0 = time.time()
def save(): open(R + 'answers.json', 'w', encoding='utf8').write(json.dumps(out, indent=1, ensure_ascii=False))
def names(): return [t for t in json.loads(unreal.ToolsetRegistry.get_all_toolset_json_schemas()) if 'fab' in json.dumps(t).lower()[:400]]
def tick(dt):
    try:
        n = time.time()
        if n < st['t']: return
        if st['now']:
            r, k, t0 = st['now']
            if not r.is_complete:
                if n - t0 < 60: return
                out.append([k, 'timeout', ''])
            elif 'Not signed in' in str(r.error) and n < T0 + J.get('signin', 0): todo.insert(0, st['call']); st['now'] = None; st['t'] = n + 20; return # the user is still at the sign-in page
            elif 'Too many requests' in str(r.error) and st.setdefault('again', 0) < 40: st['again'] += 1; todo.insert(0, st['call']); st['now'] = None; st['t'] = n + 20; return
            elif J.get('tier') and not r.error and 'choose-file' in r.get_value_as_json_string(): # several qualities of one scan: the one named in the calls
                q = json.loads(r.get_value_as_json_string()); q = json.loads(q) if isinstance(q, str) else q; L = json.loads(q['returnValue'])['files']; f = next((x for t in J['tier'] for x in L if t in x['fileName']), L[-1]); print('EMBER fab file', f['fileName']); todo.insert(0, [k, {**st['call'][1], 'FileId': f['fileId']}]); st['now'] = None; st['t'] = n + 2; return
            else: out.append([k, r.get_value_as_json_string() if not r.error else '', str(r.error)])
            st['now'] = None; save()
        elif todo:
            k, a = st['call'] = todo.pop(0)
            if k == 'schema': out.append([k, names(), [x for x in dir(unreal.AsyncFunctionResultString) if not x.startswith('_')]]); save()
            else: st['now'] = (unreal.ToolsetRegistry.execute_tool(J['toolset'], k, json.dumps(a)), k, n)
        elif not st['end']: st['end'] = n + J.get('stay', 1)
        elif J.get('packs') and n < st['end']: # asset packs make folders of their own: wait for so many new ones, until nothing has grown for 25 s
            if n > st.get('look', 0):
                st['look'] = n + 5; C = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()); new = [d for d in os.listdir(C) if d not in J['before']]; z = sum(os.path.getsize(os.path.join(r, f)) for d in new for r, _, F in os.walk(C + d) for f in F)
                if len(new) < J['packs'] or z != st.get('z'): st['z'] = z; st['still'] = n
                elif n - st['still'] > 25: out.append(['new', new, str(z)]); save(); st['end'] = n
        elif J.get('expect') and n < st['end'] and n > max(st.get('look', 0), T0 + J.get('least', 0)): # until everything has been imported
            st['look'] = n + 5; A = unreal.EditorAssetLibrary.list_assets('/Game/Fab') if unreal.EditorAssetLibrary.does_directory_exist('/Game/Fab') else []
            if all(any(w in a.lower() for a in A) for w in J['expect']):
                if st.get('n') == len(A): st['end'] = n
                st['n'] = len(A)
        elif J.get('quiet') and n < st['end']: # until nothing new has come into /Game/Fab for so many seconds
            if n > st.get('look', 0):
                st['look'] = n + 5; k = len(unreal.EditorAssetLibrary.list_assets('/Game/Fab'))
                if k != st.get('n'): st['n'] = k; st['still'] = n; print('EMBER fab', k)
                elif n - st['still'] > J['quiet']: st['end'] = n
        elif n > st['end']:
            if st.get('saved'): return
            st['saved'] = True
            if J.get('expect') or J.get('quiet'): unreal.EditorAssetLibrary.save_directory('/Game/Fab', only_if_is_dirty=True); out.append(['saved', [str(a) for a in unreal.EditorAssetLibrary.list_assets('/Game/Fab')] if unreal.EditorAssetLibrary.does_directory_exist('/Game/Fab') else [], '']); save()
            unreal.unregister_slate_post_tick_callback(H); unreal.SystemLibrary.quit_editor()
    except Exception as e: out.append(['error', repr(e), '']); save(); st['now'] = None; todo.clear()
H = unreal.register_slate_post_tick_callback(tick)
