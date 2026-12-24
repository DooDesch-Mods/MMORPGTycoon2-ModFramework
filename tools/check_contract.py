"""Check actual Lua exports, bridge operations and complete examples with the controlled native host."""
from pathlib import Path
from datetime import datetime,timezone
import argparse,hashlib,json,re,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from mt2fw import packages
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--probe',type=Path,default=ROOT/'build/bin/Release/mt2fw_docs_probe.exe');parser.add_argument('--evidence-root',type=Path,default=ROOT/'artifacts/contracts');args=parser.parse_args()
    evidence=args.evidence_root/datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ');evidence.mkdir(parents=True)
    contract=packages.read_json(ROOT/'api/contract.json')
    patch_contract=packages.read_json(ROOT/'api/experimental/patches.json')
    native_patch_header=(ROOT/'adapters/mt2/sdk/native_patches.h').read_text(encoding='utf-8')
    step_contract=packages.read_json(ROOT/'api/experimental/steps.json')
    step_path=ROOT/step_contract['header'];step_header=step_path.read_text(encoding='utf-8')
    if '#define MT2FW_MT2_STEP_DRAFT_VERSION '+str(step_contract['version'])+'u' not in step_header or hashlib.sha256(step_path.read_bytes()).hexdigest()!=step_contract['header_sha256']:
        raise RuntimeError('Step SDK header differs from its exact versioned machine contract')
    step_service=step_header.split('typedef struct MT2FW_MT2_StepServiceDraftV1 {',1)[1].split('} MT2FW_MT2_StepServiceDraftV1;',1)[0]
    if set(re.findall(r'\*(\w+)\)\(',step_service))!=set(step_contract['functions']):raise RuntimeError('Step service methods differ from the machine contract')
    recovery_contract=packages.read_json(ROOT/'api/experimental/step-recovery.json')
    recovery_path=ROOT/recovery_contract['header'];recovery_header=recovery_path.read_text(encoding='utf-8')
    if '#define MT2FW_MT2_STEP_RECOVERY_DRAFT_VERSION '+str(recovery_contract['version'])+'u' not in recovery_header or hashlib.sha256(recovery_path.read_bytes()).hexdigest()!=recovery_contract['header_sha256']:
        raise RuntimeError('Recovery SDK header differs from its exact versioned machine contract')
    recovery_service=recovery_header.split('typedef struct MT2FW_MT2_StepRecoveryDraftV1 {',1)[1].split('} MT2FW_MT2_StepRecoveryDraftV1;',1)[0]
    if set(re.findall(r'\*(\w+)\)\(',recovery_service))!=set(recovery_contract['functions']):raise RuntimeError('Recovery service methods differ from the machine contract')
    member_contract=packages.read_json(ROOT/'api/experimental/step-membership.json')
    member_path=ROOT/member_contract['header'];member_header=member_path.read_text(encoding='utf-8')
    if '#define MT2FW_MT2_STEP_MEMBERSHIP_DRAFT_VERSION '+str(member_contract['version'])+'u' not in member_header or hashlib.sha256(member_path.read_bytes()).hexdigest()!=member_contract['header_sha256']:
        raise RuntimeError('Membership SDK header differs from its exact versioned machine contract')
    member_service=member_header.split('typedef struct MT2FW_MT2_StepMembershipDraftV1 {',1)[1].split('} MT2FW_MT2_StepMembershipDraftV1;',1)[0]
    if set(re.findall(r'\*(\w+)\)\(',member_service))!=set(member_contract['functions']):raise RuntimeError('Membership service methods differ from the machine contract')
    trace_contract=packages.read_json(ROOT/'api/experimental/trace.json')
    trace_path=ROOT/trace_contract['header'];trace_header=trace_path.read_text(encoding='utf-8')
    if '#define MT2FW_MT2_TRACE_DRAFT_VERSION '+str(trace_contract['version'])+'u' not in trace_header or hashlib.sha256(trace_path.read_bytes()).hexdigest()!=trace_contract['header_sha256']:
        raise RuntimeError('Trace SDK header differs from its exact versioned machine contract')
    trace_service=trace_header.split('typedef struct MT2FW_MT2_TraceDraftV1 {',1)[1].split('} MT2FW_MT2_TraceDraftV1;',1)[0]
    if set(re.findall(r'\*(\w+)\)\(',trace_service))!=set(trace_contract['functions']):raise RuntimeError('Trace service methods differ from the machine contract')
    tick_phase=trace_contract['tick_phase']
    shared_macro='#define '+tick_phase['shared_macro']+'(phase) ('+'||'.join('(phase)==MT2FW_MT2_TRACE_'+name.upper() for name in tick_phase['shared_phases'])+')'
    if 'typedef uint32_t (MT2FW_CALL *'+tick_phase['function_type']+')(void);' not in trace_header or shared_macro not in trace_header:
        raise RuntimeError('Tick phase declaration differs from the trace machine contract')
    if 'MT2FW_CALL '+tick_phase['export']+'(void)' not in (ROOT/'adapters/mt2/runtime.cpp').read_text(encoding='utf-8'):
        raise RuntimeError('Tick phase export is missing from the adapter')
    if '#define MT2FW_MT2_PATCHES_VERSION '+str(patch_contract['version'])+'u' not in native_patch_header:
        raise RuntimeError('Native patch protocol version differs from its machine contract')
    bridge=(ROOT/'src/core/lua/api.lua').read_text(encoding='utf-8')
    generated=(ROOT/'src/core/gameplay_lua.inc').read_text(encoding='utf-8')
    bridge+=''.join(re.findall(r'R"MT2gameplay\((.*?)\)MT2gameplay"',generated,re.S))
    host_names=set(re.findall(r"call\('([^']+)'",bridge))
    described={op for f in contract['functions'] for op in f['host_operations']}
    if host_names!=described:raise RuntimeError('Lua bridge operations differ: '+str(host_names^described))
    runtime=(ROOT/'src/core/core.cpp').read_text(encoding='utf-8')
    event_block=re.search(r'const std::set<std::string> events = \{([^}]+)\}',runtime)
    if not event_block:raise RuntimeError('Runtime event declaration format changed; update checker')
    actual_events=set(re.findall(r'"([^"]+)"',event_block[1]))
    if actual_events!={e['name'] for e in contract['events']}:raise RuntimeError('Runtime event names differ from contract')
    capability_block=re.search(r'allowed_capabilities = \{([^}]+)\}',runtime)
    if not capability_block or set(re.findall(r'"([^"]+)"',capability_block[1]))!=set(contract['capabilities']):raise RuntimeError('Runtime capabilities differ from contract')
    if packages.CAPABILITIES!=set(contract['capabilities']):raise RuntimeError('Package capabilities differ from contract')
    probe=evidence/'probe';probe.mkdir();(probe/'main.lua').write_text("for group, values in pairs(mt2) do for name, value in pairs(values) do if type(value) == 'function' then mt2.log.info('@export '..group..'.'..name) end end end\n",encoding='utf-8')
    packages.atomic_json(probe/'mod.json',{'id':'docs.exports','name':'Export probe','version':'1.0.0','api_version':'1.0.0','type':'lua','entry':'main.lua','capabilities':[],'multiplayer':'singleplayer'})
    rows=[]
    for index,directory in enumerate([probe]+sorted((ROOT/'examples').iterdir())):
        if directory!=probe and (not directory.is_dir() or packages.read_json(directory/'mod.json')['type']!='lua'):continue
        output=evidence/(directory.name+'.json');log=evidence/(directory.name+'.log')
        result=subprocess.run([str(args.probe),str(directory),str(output)],cwd=evidence,capture_output=True,text=True,encoding='utf-8',timeout=15)
        log.write_text(result.stdout+result.stderr,encoding='utf-8')
        if result.returncode:raise RuntimeError('Real Lua fixture failed: '+str(log))
        value=packages.read_json(output)
        required_examples={
            'native-app':{'ui.app','ui.native'},
            'window-rows':{'ui.rows','ui.input'},
            'build-tool':{'tools.state'},
            'document-app':{'ui.app','ui.document'},
            'world-dashboard':{'ui.app','ui.native','objects.building','world.region','world.simulation','world.software'},
            'terrain-reader':{'gameplay.query','camera.get','world.status'},
            'speed-key':{'time.set'},
            'price-panel':{'gameplay.query','gameplay.action'},
            'monster-respawn':{'gameplay.query','gameplay.action'},
            'quest-rewards':{'gameplay.query','gameplay.action'}
        }
        observed={row['operation'] for row in value['host_calls']}
        missing=required_examples.get(directory.name,set())-observed
        if missing:raise RuntimeError('Complete example did not exercise its API: '+directory.name+': '+str(missing))
        if directory.name=='terrain-reader':
            gameplay={row['arguments']['operation'] for row in value['host_calls'] if row['operation']=='gameplay.query'}
            if gameplay!={'regions.at','terrain.heights','terrain.samples'}:raise RuntimeError('Terrain Reader did not exercise its three native query wrappers')
        if directory==probe:
            expected={f['name'][4:] for f in contract['functions']}
            if set(value['exports'])!=expected:raise RuntimeError('Actual loaded Lua exports differ: '+str(set(value['exports'])^expected))
            actual_targets={target['id']:target for target in value['patch_targets']}
            documented_targets={target['id']:target for target in patch_contract['targets']}
            if actual_targets.keys()!=documented_targets.keys():raise RuntimeError('Patch target catalog differs from runtime discovery')
            for target_id,actual in actual_targets.items():
                documented=documented_targets[target_id]
                for field in ('origin','phases','modes'):
                    if actual[field]!=documented[field]:raise RuntimeError('Patch target '+target_id+' differs in '+field)
                slots=[slot['id'] for slot in documented['write_slots']]
                if slots!=([actual['write_slot']] if 'write_slot' in actual else []):raise RuntimeError('Patch target '+target_id+' writable slot differs')
        rows.append({'example':directory.name,'active':all(m['active'] for m in value['mods']),'receipt':output.name})
    summary={'exports':len(contract['functions']),'patch_targets':len(patch_contract['targets']),'patch_protocol_version':patch_contract['version'],'events':len(actual_events),'host_operations':len(host_names),'examples':rows,'fixture_only':True,'native_game_effects':'Retained game acceptance is separate; these checks run real Lua with a synthetic host.'}
    packages.atomic_json(evidence/'summary.json',summary);packages.atomic_json(ROOT/'artifacts/contract-current.json',{'evidence':str(evidence),'summary':summary})
    print('info: actual exports/events/bridge and '+str(len(rows)-1)+' complete Lua examples checked; evidence='+str(evidence))
if __name__=='__main__':
    try:main()
    except (OSError,ValueError,RuntimeError,subprocess.TimeoutExpired) as error:print('error: '+str(error),file=sys.stderr);sys.exit(1)
