import json,hashlib,sys
from pathlib import Path
import pytest
R=Path(__file__).resolve().parents[1];sys.path.insert(0,str(R))
@pytest.fixture(scope='module')
def f():
 p=R/'fixtures/r04/manifest.json'
 if not p.exists():pytest.skip('Private reference bank unavailable; run tools/r04_replay.py')
 m=json.loads(p.read_text());return {x['id']:x for x in m['fixtures']}
def obs(f,id):return f[id]['observation']
def terra(f,id):return next(x for x in obs(f,id)['saved_characters'] if x['slot']==0)
def test_bank_unique_and_hashes(f):
 assert len(f)==46 and len(set(x['hashes']['save_state_path'] for x in f.values()))==46
 for x in f.values():
  for k in ('save_state_path','sram_path','reference_screenshot'):assert hashlib.sha256((R/'fixtures/r04'/x[k]).read_bytes()).hexdigest()==x['hashes'][k]
def test_real_field_progress(f):
 assert obs(f,'town_control')['party_tile']==[38,49] and obs(f,'town_south_path')['party_tile'][1]<49
 assert obs(f,'town_border')['active_map']==19 and obs(f,'north_bridge_0027')['active_map']==39

def test_live_battle_observation(f):
 start=obs(f,'guard_battle_start')['live_battle_targets'];reward=obs(f,'guard_reward_xp')['live_battle_targets'];assert len([x for x in start if x['slot']>=4 and x['hp']>0])==2;assert all(x['hp']==0 for x in reward if x['slot']>=4)

def test_real_reward(f):
 a,b=obs(f,'town_control'),obs(f,'guard_victory_field');assert b['saved_gil']-a['saved_gil']==96;assert b['saved_inventory']==[{'slot':0,'id':232,'qty':1}];assert terra(f,'guard_victory_field')['xp']-terra(f,'town_control')['xp']==32

def test_real_cure(f):
 a,b=terra(f,'cure_available'),terra(f,'cure_applied');assert (a['hp'],a['mp'],b['hp'],b['mp'])==(41,24,63,19)

def test_branch_no_cross_contamination(f):
 assert terra(f,'menu_closed')['hp']==41 and terra(f,'menu_closed')['mp']==24;assert terra(f,'cure_applied')['hp']==63

def test_four_encounters(f):
 for a,b in [('guard_battle_start','guard_victory_field'),('lobo_battle_start','lobo_victory_field'),('third_guard_start','third_guard_victory'),('pincer_battle_start','pincer_victory')]:
  assert f[a]['phase']=='battle' and f[b]['phase'] in ('field','cutscene') and f[a]['frame']<f[b]['frame']
