import json,pathlib,subprocess,tempfile,sys
sanitize = "--sanitize" in sys.argv
extra = ["-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-mllvm", "-asan-globals=0"] if sanitize else []
root=pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
 exe=pathlib.Path(d)/'test'
 subprocess.run(['clang','-fshort-wchar','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-O1',*extra,str(root/'tests/test_payload.c'),'-o',str(exe)],check=True)
 p=[json.loads(line)['args']['activity'] for line in subprocess.check_output([exe],text=True).splitlines()]
 assert p[0]['type']==2 and p[0]['status_display_type']==2
 assert p[0]['name']=='Winamp' and p[0]['details']=='Get "Lucky" \\ 夜'
 assert p[0]['state']=='by Daft Punk | MP3 | 44.1 kHz | 320 kbps | Stereo'
 assert p[0]['timestamps']=={'start':1700000000123,'end':1700000369123}
 assert p[0]['assets']['large_image']=='https://example.com/art.jpg'
 assert p[1]['state'].startswith('Paused | by Daft Punk | MP3') and p[1]['timestamps']==p[0]['timestamps'] and 'assets' not in p[1]
 assert p[2] is None
 assert 'end' not in p[3]['timestamps']
 assert p[4]['details']=='a'*127
 assert p[5]['status_display_type']==0 and p[5]['state']=='Paused' and p[5]['timestamps']=={'start':1700000000123,'end':1700000178123}
 assert p[6]['details']=='Macho Man' and 'assets' not in p[6] and 'state' not in p[6]
 print('PASS: bounded fingerprint grace period, BOM-prefixed JSON, SongRec JSON matched/unmatched/missing artist/no cover/invalid URL, persistent cache identity and expiry, fingerprint-mode and per-file cache isolation; title-only fallback removed, ambiguous full-title rejection, local cache isolation; separator-free MusicBrainz credits, collaboration punctuation and accents, repeated prefixes, inline video tags, Deezer combined fallback, resolved metadata cache, emoji cleaning, dash splitting, filename fallback, non-Latin matching, meaningful version preservation, artwork cache TTL and isolation, provider cooldown, retry backoff;  Deezer match/reject fixture, Unicode escape decoding, combined title splitting, paused timestamp re-anchoring, status display modes, activity type, display name, JSON escaping, Unicode boundary, millisecond timestamps, artwork URL, paused state, clear presence, unknown duration, URL encoding, MBID validation, JSON field extraction, cover thumbnail fixture, score threshold, IPC integer framing.')
with tempfile.TemporaryDirectory() as d:
 exe=pathlib.Path(d)/'pause'
 subprocess.run(['clang','-fshort-wchar','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-O1',*extra,str(root/'tests/test_pause.c'),'-o',str(exe)],check=True)
 a=[json.loads(line)['args']['activity'] for line in subprocess.check_output([exe],text=True).splitlines()]
 base=1700000000000
 assert len(a)==14, len(a)
 assert a[0]['timestamps']=={'start':base-83000,'end':base-83000+369000}
 assert a[1]['timestamps']==a[2]['timestamps']=={'start':base+1000}
 assert a[1]['state'].startswith('Paused | by Artist | MP3') and a[1]['type']==2
 assert a[2]['assets']['large_image']=='https://example.com/late-art.jpg'
 assert a[3]['timestamps']=={'start':base+14000-120000,'end':base+14000-120000+369000}
 assert a[4]['timestamps']=={'start':base+22500-25000,'end':base+22500-25000+369000}
 assert a[5] is None
 assert a[6]['timestamps']=={'start':base+1000}
 assert a[7]['timestamps']=={'start':base+29000-45000,'end':base+29000-45000+369000} and not a[7]['state'].startswith('Paused')
 assert a[8]['timestamps']=={'start':base+33000}
 assert 'timestamps' not in a[9] and a[9]['state'].startswith('Paused')
 assert a[10] is None
 assert a[11]['timestamps']=={'start':base+41000} and a[11]['details']=='Other'
 assert 'timestamps' not in a[12] and a[13] is None
 print('PASS: pause-mode parser and legacy defaults; simulated Winamp IPC and live INI reload; playing -> paused -> resumed -> paused -> stopped; elapsed timer anchored to sampled pause; late artwork, seeks, reconnect and mode changes preserve anchor; new track and second pause reset anchor; hide clears once, avoids repeated clears; progress correction after 8 s and seek; send throttling; global ShowPaused/ShowProgress; unknown duration, end-of-track and tick wrap; 14 decoded Discord activity payloads.')
with tempfile.TemporaryDirectory() as d:
 exe=pathlib.Path(d)/'loop'
 subprocess.run(['clang','-fshort-wchar','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-O1',*extra,str(root/'tests/test_loop.c'),'-o',str(exe)],check=True)
 frames=[(int(t),json.loads(j)) for t,j in (line.split(' ',1) for line in subprocess.check_output([exe],text=True).splitlines())]
 assert [t for t,j in frames]==[1000,2000,3000,4000,6000,7200,8200,16200,17200,19000,21000,22000]
 assert all(j['cmd']=='SET_ACTIVITY' and j['args']['pid']==1234 for t,j in frames)
 assert [int(j['nonce']) for t,j in frames]==list(range(1,13))
 a=[j['args']['activity'] for t,j in frames];base=1700000000000
 assert a[0]['timestamps']=={'start':base-83000,'end':base-83000+369000}
 assert a[1]['timestamps']==a[2]['timestamps']==a[4]['timestamps']==a[5]['timestamps']=={'start':base+1000}
 assert a[2]['assets']['large_image']=='https://example.com/late-art.jpg' and a[2]['details']=='Identified Song'
 assert a[3] is None
 assert a[6]['timestamps']=={'start':base+7200-120000,'end':base+7200-120000+369000}
 assert a[7]['timestamps']=={'start':a[6]['timestamps']['start']+8000,'end':a[6]['timestamps']['end']+8000}
 assert a[8]['timestamps']=={'start':base+16000-120000,'end':base+16000-120000+369000} and not a[8]['state'].startswith('Paused')
 assert a[9]['timestamps']=={'start':base+18000-150000,'end':base+18000-150000+369000}
 assert a[10] is None and a[11] is None
 print('PASS: actual worker loop with simulated named pipe; 12 framed SET_ACTIVITY messages over a scripted 21-second session; built-in application ID in handshake and reconnect, artwork arriving during pause, one hide clear, mode switch, paused seek, 8-second refresh, resume, playing seek, stop and shutdown; no extra activity writes while hidden or elapsed timer is stable.')

with tempfile.TemporaryDirectory() as d:
 exe=pathlib.Path(d)/'dialog'
 subprocess.run(['clang','-fshort-wchar','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-O1',*extra,str(root/'tests/test_dialog.c'),'-o',str(exe)],check=True)
 print(subprocess.check_output([exe],text=True).strip())
with tempfile.TemporaryDirectory() as d:
 exe=pathlib.Path(d)/'arbitration'
 subprocess.run(['clang','-fshort-wchar','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-O1',*extra,str(root/'tests/test_arbitration.c'),'-o',str(exe)],check=True)
 print(subprocess.check_output([exe],text=True).strip())
with tempfile.TemporaryDirectory() as d:
 exe=pathlib.Path(d)/'fingerprint_worker'
 subprocess.run(['clang','-fshort-wchar','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-O1',*extra,str(root/'tests/test_fingerprint_worker.c'),'-o',str(exe)],check=True)
 print(subprocess.check_output([exe],text=True).strip())
if sanitize:
 print("PASS: all six portable harnesses under ASan (stack/heap, global instrumentation disabled) and UBSan.")
