"""One owned diagnostic stage, gated by real same-kernel prerequisites; no failure replay."""
import argparse,hashlib,json,os,re,subprocess,time
from pathlib import Path
from controller import Artifact,Journal,LiveOps,write_json,execute,checked_screen_capture_after,swipe_once_binding
from cdc_circuit_breaker import CdcCircuitBreaker
from package_trial import ROOT,prove_payload
from policy import LogPolicy,Decision,Refuse
from procguard import LiveLock
from startup_watch import StartupObservation
from trial_evidence import verify
from clock_evidence import verify as verify_clock
from diagnostic_candidate import WLED_VERSION, LOG_VERSION, WLED_LANE_VERSION, WLED_STAGE2_VERSION, PERIPH_V740_VERSION, PERIPH_V740_KERNEL_SHA, PERIPH_V740_R2_KERNEL_SHA, PERIPH_V740_R3_KERNEL_SHA, PERIPH_V741_KERNEL_SHA, PERIPH_V742_KERNEL_SHA, PERIPH_V743_KERNEL_SHA, PERIPH_V743_R2_KERNEL_SHA, PERIPH_V743_R3_KERNEL_SHA, PERIPH_V744_KERNEL_SHA, PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V740_REPORT, verify_record
from ram_library import load as load_ram,require_same_library
from owner_metadata import verify as verify_owner_metadata
from native_prerequisite import verify as verify_native_prerequisite
from png_encoder_prerequisite import inspect as verify_png_prerequisite
from native_png_prerequisite import verify as verify_native_png_prerequisite

SELFTEST_DONE_FILENAME='selftest-done.json'
MAC_SSH_HOST=os.environ.get('LILAC_MAC_SSH_HOST','ciscohe@CiscoMac.local')
def mac_ssh_command():
    configured=os.environ.get('LILAC_SSH')
    if configured:return [configured,'-o','BatchMode=yes','-o','ConnectTimeout=8','-o','StrictHostKeyChecking=yes',MAC_SSH_HOST]
    git_ssh=Path('C:/Program Files/Git/usr/bin/ssh.exe')
    return [str(git_ssh) if git_ssh.is_file() else 'ssh','-o','BatchMode=yes','-o','ConnectTimeout=8','-o','StrictHostKeyChecking=yes',MAC_SSH_HOST]

def prerequisites(record, args):
    mode=record['trial_mode'];kernel=record['kernel_sha256'];version=record.get('version');proof={}
    if version in (WLED_STAGE2_VERSION, PERIPH_V740_VERSION) and mode in ('ramcpu','gpu'):
        from package_trial import REVIEWED_WALLPAPER_SHIM_R1_BLOB, REVIEWED_GALLIUM_M5_R1_BLOB, REVIEWED_GALLIUM_M5_R2_BLOB, REVIEWED_GALLIUM_M5_R3_BLOB, REVIEWED_GALLIUM_M5_R3B_BLOB, REVIEWED_GALLIUM_M5_R3C_BLOB, REVIEWED_GALLIUM_M6_R1_BLOB, REVIEWED_GALLIUM_M6_R2_BLOB, REVIEWED_GALLIUM_M6_R3_BLOB, REVIEWED_GALLIUM_M7_R1_BLOB, REVIEWED_GALLIUM_M7_R2_BLOB, REVIEWED_GALLIUM_M7_R4_BLOB, REVIEWED_GALLIUM_M8_R1_BLOB, REVIEWED_GALLIUM_M8_R2_BLOB, REVIEWED_GALLIUM_M9_R1_BLOB, REVIEWED_GALLIUM_M9_R2_BLOB, REVIEWED_GALLIUM_M10_R1_BLOB, REVIEWED_GALLIUM_M10_R2_BLOB, REVIEWED_GALLIUM_M11_R1_BLOB, REVIEWED_GALLIUM_M11_R2_BLOB, REVIEWED_GALLIUM_M12_R1_BLOB, REVIEWED_GALLIUM_M12_R2_BLOB, REVIEWED_GALLIUM_M13_BLOB, REVIEWED_GALLIUM_M14_BLOB, REVIEWED_GALLIUM_M15_R1_BLOB, REVIEWED_GALLIUM_M15_R2_BLOB, REVIEWED_GALLIUM_M15_R2B_TURBO_BLOB, REVIEWED_GALLIUM_M15_R2B_TURBO_R2_BLOB, REVIEWED_GALLIUM_M15_R2C_RAM_R3_BLOB, REVIEWED_GALLIUM_M15_R3_RAM_R4_BLOB, REVIEWED_GALLIUM_M15_R3_RAM_R4B_BLOB, REVIEWED_GALLIUM_M15_R4_STAGE4_RAM_R5_BLOB, REVIEWED_GALLIUM_M15_R5_STAGE4_P2_RAM_R6_BLOB, REVIEWED_GALLIUM_M15_R5_STAGE4_P2_RAM_R6_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R6_STAGE3_SPI_RAM_R7_BLOB, REVIEWED_GALLIUM_M15_R6_STAGE3_SPI_RAM_R7_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R7_STAGE3_FAR0X10_RAM_R8_BLOB, REVIEWED_GALLIUM_M15_R7_STAGE3_FAR0X10_RAM_R8_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R8_STAGE3_FAR0X4_RAM_R9_BLOB, REVIEWED_GALLIUM_M15_R8_STAGE3_FAR0X4_RAM_R9_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R9_STAGE3_MPS_D8F18H_RAM_R10_BLOB, REVIEWED_GALLIUM_M15_R9_STAGE3_MPS_D8F18H_RAM_R10_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R10_STAGE3_TEXLAYOUT_SPI_RAM_R11_BLOB, REVIEWED_GALLIUM_M15_R10_STAGE3_TEXLAYOUT_SPI_RAM_R11_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R11_STAGE4_XR10_RAM_R12_BLOB, REVIEWED_GALLIUM_M15_R11_STAGE4_XR10_RAM_R12_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R12_STAGE5_RAM_R13_STAGE5_BLOB, REVIEWED_GALLIUM_M15_R14_STAGE5_RAM_R14_STAGE5_BLOB, REVIEWED_GALLIUM_M15_R15_STAGE6_RAM_R15_STAGE6_BLOB, REVIEWED_GALLIUM_M15_R16_STAGE6_RAM_R16_STAGE6_BLOB, REVIEWED_GALLIUM_M15_R17_STAGE7_RAM_R17_STAGE7_BLOB
        assert record.get('ram_library_binding',{}).get('blob_sha256') in (REVIEWED_WALLPAPER_SHIM_R1_BLOB, REVIEWED_GALLIUM_M5_R1_BLOB, REVIEWED_GALLIUM_M5_R2_BLOB, REVIEWED_GALLIUM_M5_R3_BLOB, REVIEWED_GALLIUM_M5_R3B_BLOB, REVIEWED_GALLIUM_M5_R3C_BLOB, REVIEWED_GALLIUM_M6_R1_BLOB, REVIEWED_GALLIUM_M6_R2_BLOB, REVIEWED_GALLIUM_M6_R3_BLOB, REVIEWED_GALLIUM_M7_R1_BLOB, REVIEWED_GALLIUM_M7_R2_BLOB, REVIEWED_GALLIUM_M7_R4_BLOB, REVIEWED_GALLIUM_M8_R1_BLOB, REVIEWED_GALLIUM_M8_R2_BLOB, REVIEWED_GALLIUM_M9_R1_BLOB, REVIEWED_GALLIUM_M9_R2_BLOB, REVIEWED_GALLIUM_M10_R1_BLOB, REVIEWED_GALLIUM_M10_R2_BLOB, REVIEWED_GALLIUM_M11_R1_BLOB, REVIEWED_GALLIUM_M11_R2_BLOB, REVIEWED_GALLIUM_M12_R1_BLOB, REVIEWED_GALLIUM_M12_R2_BLOB, REVIEWED_GALLIUM_M13_BLOB, REVIEWED_GALLIUM_M14_BLOB, REVIEWED_GALLIUM_M15_R1_BLOB, REVIEWED_GALLIUM_M15_R2_BLOB, REVIEWED_GALLIUM_M15_R2B_TURBO_BLOB, REVIEWED_GALLIUM_M15_R2B_TURBO_R2_BLOB, REVIEWED_GALLIUM_M15_R2C_RAM_R3_BLOB, REVIEWED_GALLIUM_M15_R3_RAM_R4_BLOB, REVIEWED_GALLIUM_M15_R3_RAM_R4B_BLOB, REVIEWED_GALLIUM_M15_R4_STAGE4_RAM_R5_BLOB, REVIEWED_GALLIUM_M15_R5_STAGE4_P2_RAM_R6_BLOB, REVIEWED_GALLIUM_M15_R5_STAGE4_P2_RAM_R6_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R6_STAGE3_SPI_RAM_R7_BLOB, REVIEWED_GALLIUM_M15_R6_STAGE3_SPI_RAM_R7_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R7_STAGE3_FAR0X10_RAM_R8_BLOB, REVIEWED_GALLIUM_M15_R7_STAGE3_FAR0X10_RAM_R8_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R8_STAGE3_FAR0X4_RAM_R9_BLOB, REVIEWED_GALLIUM_M15_R8_STAGE3_FAR0X4_RAM_R9_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R9_STAGE3_MPS_D8F18H_RAM_R10_BLOB, REVIEWED_GALLIUM_M15_R9_STAGE3_MPS_D8F18H_RAM_R10_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R10_STAGE3_TEXLAYOUT_SPI_RAM_R11_BLOB, REVIEWED_GALLIUM_M15_R10_STAGE3_TEXLAYOUT_SPI_RAM_R11_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R11_STAGE4_XR10_RAM_R12_BLOB, REVIEWED_GALLIUM_M15_R11_STAGE4_XR10_RAM_R12_STAGE4_BLOB, REVIEWED_GALLIUM_M15_R12_STAGE5_RAM_R13_STAGE5_BLOB, REVIEWED_GALLIUM_M15_R14_STAGE5_RAM_R14_STAGE5_BLOB, REVIEWED_GALLIUM_M15_R15_STAGE6_RAM_R15_STAGE6_BLOB, REVIEWED_GALLIUM_M15_R16_STAGE6_RAM_R16_STAGE6_BLOB, REVIEWED_GALLIUM_M15_R17_STAGE7_RAM_R17_STAGE7_BLOB)
        lane_obs=json.loads((ROOT/'reproducibility/wled-lane-v733-actual-observation-20261205.json').read_bytes())
        assert lane_obs['version']==WLED_LANE_VERSION and lane_obs['original_trial_result']=='PASS'
        assert lane_obs['stage2_gate']['stage2_direct_eligible'] and lane_obs['stage2_gate']['verdict']=='PASS_STAGE2_ELIGIBLE'
        shim_obs=json.loads((ROOT/'reproducibility/wallpaper-shim-r1-actual-observation-20261205.json').read_bytes())
        assert shim_obs['ram_package']['blob_sha256']==REVIEWED_WALLPAPER_SHIM_R1_BLOB
        assert shim_obs['cpu_admission']['result']=='PASS' and shim_obs['gpu_permanent_shim_verification']['result']=='PASS'
        out={'wled_stage1_gate':lane_obs['stage2_gate'],
             'wallpaper_shim_cpu_token':shim_obs['cpu_admission']['token'],
             'wallpaper_shim_gpu_token':shim_obs['gpu_permanent_shim_verification']['token']}
        if version==PERIPH_V740_VERSION:
            assert kernel in (PERIPH_V740_KERNEL_SHA, PERIPH_V740_R2_KERNEL_SHA, PERIPH_V740_R3_KERNEL_SHA, PERIPH_V741_KERNEL_SHA, PERIPH_V742_KERNEL_SHA, PERIPH_V743_KERNEL_SHA, PERIPH_V743_R2_KERNEL_SHA, PERIPH_V743_R3_KERNEL_SHA, PERIPH_V744_KERNEL_SHA, PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA)
            v740_obs=json.loads((ROOT/PERIPH_V740_REPORT).read_bytes())
            assert v740_obs['version']==PERIPH_V740_VERSION and v740_obs['audit_verdict']=='PASS' and v740_obs['audit_checks_passed']=='13/13'
            out['v740_offline_audit']=v740_obs['audit_checks_passed']
        return out
    if mode!='private':
        assert args.private_evidence, 'Same-kernel private evidence is required'
        proof['private']=verify(args.private_evidence,'private',kernel,version)
        if 'screen_snapshot_binding' in record:
            assert proof['private'].get('screen',{}).get('current_boot_source_and_payload_checked'), 'Screenshot evidence needs the same-kernel successful private capture first'
    if mode in ('owner','ready','gpu'):
        assert args.rpm_evidence, 'Actual RPM clock evidence is required'
        proof['rpm']=verify_clock(args.rpm_evidence)
    if mode in ('ready','gpu'):
        assert args.owner_evidence, 'Same-kernel owner evidence is required'
        proof['owner']=verify(args.owner_evidence,'owner',kernel,version)
    if mode=='gpu':
        joint_native_png=None
        assert args.ready_evidence and args.cpu_evidence
        proof['ready']=verify(args.ready_evidence,'ready',kernel,version)
        proof['ramcpu']=verify(args.cpu_evidence,'ramcpu',kernel,version)
        require_same_library(record,proof['ramcpu'])
        if 'metal_resources' in record:
            assert getattr(args,'gles_evidence',None),'Native resource probe needs actual full GLES stage first'
            proof['gles']=verify(args.gles_evidence,'gpu',kernel,version)
            assert proof['gles']['ram_library_binding']['library_sha256']==record['metal_resources']['gles_library_sha256']
        if record.get('exception_observer',{}).get('registration_only'):
            assert getattr(args,'native_evidence',None),'Short registration needs exact complete native hardware evidence'
            if (record.get('exception_observer',{}).get('png_filter_encoder') and getattr(args,'png_evidence',None)
                and Path(args.native_evidence).resolve()==Path(args.png_evidence).resolve()):
                joint_native_png=verify_native_png_prerequisite(args.native_evidence,record['metal_resources'],kernel,
                    record['exception_observer']['png_imageio_encoder_source_sha256'],version)
            proof['native']=joint_native_png[0] if joint_native_png else verify_native_prerequisite(args.native_evidence,record['metal_resources'],kernel,version)
            assert proof['native']==record['exception_observer']['prior_native_hardware_proof'],'Embedded native proof differs from original actual stage'
        if record.get('exception_observer',{}).get('png_filter_encoder'):
            assert getattr(args,'png_evidence',None),'PNG encoder requires exact shared-source native pixel/profile/metadata reference'
            proof['png_encoder']=joint_native_png[1] if joint_native_png else verify_png_prerequisite(args.png_evidence,record['metal_resources'],kernel,record['exception_observer']['png_imageio_encoder_source_sha256'],version=version)
            assert proof['png_encoder']==record['exception_observer']['png_encoder_prior_proof']
    return proof

class DiagnosticPolicy(LogPolicy):
    def feed(self,line,now):
        super().feed(line,now)
        if self.live:
            if 'selftest -> WRONG' in line:self.recoverable='GPU_SELFTEST_FAILED'
            if re.search(r'SWEET VM RO END snap=[12] valid=0',line):self.recoverable='VM_METADATA_INVALID'
            for label,pattern in (('GPU_OWNER_FAILED',r'SWEET SG OWN END snap=[12] result=(-?\d+)'),
                                  ('GPU_READY_FAILED',r'SWEET SCATTER READY END result=(-?\d+)')):
                match=re.search(pattern,line)
                if match and int(match[1])!=0:self.recoverable=label
            if 'SWEET GPU: scatter timeout ' in line:self.recoverable='GPU_SCATTER_SUBMIT_TIMEOUT'
            if re.search(r'SWEET METAL RESOURCE END result=[1-9]',line):self.recoverable='METAL_RESOURCE_PROBE_FAILED'
            if re.search(r'SWEET METAL QUEUE END result=[1-9]',line):self.recoverable='METAL_QUEUE_PROBE_FAILED'
            if re.search(r'SWEET AIR COMPUTE END result=[1-9]',line):self.recoverable='AIR_COMPUTE_PROBE_FAILED'
            if re.search(r'SWEET AIR RENDER END result=[1-9]',line):self.recoverable='AIR_RENDER_PROBE_FAILED'
            if re.search(r'SWEET AIR CONSTANTS END result=[1-9]',line):self.recoverable='AIR_CONSTANTS_PROBE_FAILED'
            if re.search(r'SWEET METAL DISCOVERY END result=[1-9]',line):self.recoverable='METAL_DISCOVERY_PROBE_FAILED'
            if 'failed assertion ' in line and 'MTLAddDevice' in line:self.recoverable='METAL_REGISTRY_ASSERTION'
            if 'SWEET METAL missing class=' in line and ' selector=' in line:self.recoverable='METAL_API_UNIMPLEMENTED'
            if re.search(r'SWEET EXCEPTION detail call=\d+ reason="-\[SweetMTL\w+ [^ ]+\]: unrecognized selector',line):self.recoverable='METAL_API_UNIMPLEMENTED'
            if re.search(r'SWEET AIR XR END result=[1-9]',line):self.recoverable='AIR_XR_PROBE_FAILED'
            if re.search(r'SWEET METAL SURFACE END result=[1-9]',line):self.recoverable='METAL_IOSURFACE_PROBE_FAILED'
            if re.search(r'SWEET METAL MIPS END result=[1-9]',line):self.recoverable='METAL_MIPMAP_PROBE_FAILED'
            if re.search(r'SWEET AIR NARROW END result=[1-9]',line):self.recoverable='AIR_NARROW_PROBE_FAILED'
            if re.search(r'SWEET AIR HALF END result=[1-9]',line):self.recoverable='AIR_HALF_PROBE_FAILED'
            if re.search(r'SWEET METAL MRT END result=[1-9]',line):self.recoverable='METAL_MRT_PROBE_FAILED'
            if re.search(r'SWEET AIR SAMPLER END result=[1-9]',line):self.recoverable='AIR_SAMPLER_PROBE_FAILED'
            if re.search(r'SWEET PROGRAM CACHE (?:roundtrip [^\r\n]*valid=0|PRIME END result=[1-9]|PRIME caller result=-)',line):self.recoverable='PROGRAM_CACHE_PROBE_FAILED'
            if re.search(r'SWEET AIR STATIC HALF END result=[1-9]',line):self.recoverable='AIR_STATIC_HALF_PROBE_FAILED'
            if re.search(r'SWEET CLEAR CACHE END result=[1-9]',line):self.recoverable='CLEAR_CACHE_PROBE_FAILED'
            if re.search(r'SWEET IR3 CACHE PROBE END result=[1-9]',line):self.recoverable='IR3_CACHE_PROBE_FAILED'
            if re.search(r'SWEET DEPTH32 END result=[1-9]',line):self.recoverable='DEPTH32_PROBE_FAILED'
            if re.search(r'SWEET STENCIL8 END result=[1-9]',line):self.recoverable='STENCIL8_PROBE_FAILED'
            if re.search(r'SWEET MEMORYLESS END result=[1-9]',line):self.recoverable='MEMORYLESS_PROBE_FAILED'
            if re.search(r'SWEET MULTISAMPLE END result=[1-9]',line):self.recoverable='MULTISAMPLE_PROBE_FAILED'
            if re.search(r'SWEET PRESENT PROBE END result=[1-9]',line):self.recoverable='PRESENTATION_PROBE_FAILED'
            if re.search(r'SWEET METAL PROBES END process=backboardd result=[1-9]',line):self.recoverable='BACKGROUND_METAL_SUITE_FAILED'
            if re.search(r'SWEET GLES SUITE END result=[1-9]',line):self.recoverable='GPU_SELFTEST_FAILED'
            if re.search(r'SWEET CA MATRIX (?:INSTALL|VERIFY|END) result=[1-9]',line):self.recoverable='CA_MATRIX_PROBE_FAILED'
            if re.search(r'SWEET METAL REQUEST CONFIG pid=\d+ installed=[0-5] expected=6',line):self.recoverable='REQUEST_OBSERVER_INSTALL_INCOMPLETE'
            if re.search(r'SWEET METAL REQUEST CONFIG pid=\d+ installed=(?:[0-9]|1[0-2]) expected=13',line):self.recoverable='REQUEST_OBSERVER_INSTALL_INCOMPLETE'
            if re.search(r'SWEET PSG CONFIG pid=\d+ revision=1 installed=[0-4] expected=5',line):self.recoverable='POSTER_SNAPSHOT_GATE_INSTALL_INCOMPLETE'
            if re.search(r'SWEET PSG CONFIG pid=\d+ revision=2 installed=[0-6] expected=7',line):self.recoverable='POSTER_SNAPSHOT_GATE_INSTALL_INCOMPLETE'
            if re.search(r'SWEET ASCOPE CONFIG pid=\d+ revision=1 installed=0',line):self.recoverable='AEGIR_SNAPSHOT_SCOPE_INSTALL_FAILED'
            if re.search(r'SWEET ASCOPE CALL pid=\d+ call=\d+ result=-[1-9]',line):self.recoverable='AEGIR_SNAPSHOT_SCOPE_DIRECTORY_FAILED'
            if re.search(r'SWEET RQUEUE CONFIG pid=\d+ revision=1 installed=0',line):self.recoverable='ORIGINAL_RENDER_QUEUE_OBSERVER_REFUSED'
            if re.search(r'SWEET RQUEUE RESULT pid=\d+ call=\d+ status=5 error_nil=0',line):self.recoverable='ORIGINAL_METAL_COMMAND_ERROR'
            if re.search(r'SWEET RBYTES REFUSED pid=\d+ call=\d+',line):self.recoverable='ORIGINAL_READBACK_OBSERVER_REFUSED'
            if re.search(r'SWEET QUAD ROUTE CONFIG pid=\d+ installed=(?:[0-9]|1[01]) expected=12',line):self.recoverable='QUAD_ROUTE_OBSERVER_INSTALL_INCOMPLETE'
            if re.search(r'SWEET QUAD ROUTE CONFIG pid=\d+ installed=(?:[0-9]|1[0-9]|2[0-5]) expected=26',line):self.recoverable='QUAD_ROUTE_OBSERVER_INSTALL_INCOMPLETE'
            if re.search(r'SWEET QUAD ROUTE CONFIG pid=\d+ installed=(?:[0-9]|1[0-9]|2[0-6]) expected=27',line):self.recoverable='QUAD_ROUTE_OBSERVER_INSTALL_INCOMPLETE'
            if re.search(r'SWEET QUAD ROUTE CONFIG pid=\d+ installed=(?:[0-9]|[12][0-9]|3[0-2]) expected=33',line):self.recoverable='QUAD_ROUTE_OBSERVER_INSTALL_INCOMPLETE'
            if re.search(r'SWEET CIF10 REFERENCE END result=[1-9]',line):self.recoverable='CIF10_PNG_REFERENCE_FAILED'
            if 'CRASH AegirPoster reason ns 7 code 0x3: extension check-in timeout' in line:self.recoverable='EXTENSION_CHECKIN_TIMEOUT'
            if re.search(r'SWEET PCINV (?:END pid=\d+ phase=[BA]|COMPLETE pid=\d+) result=-?[1-9]\d*',line):self.recoverable='PROGRAM_CACHE_INVENTORY_FAILED'
    def decision(self,now):
        result=super().decision(now)
        if result.kind=='PASS' and getattr(self,'minimum',0)>now:return Decision('WAIT','DIAGNOSTIC_WINDOW')
        return result

class DiagnosticOps(StartupObservation,LiveOps):
    def _read_selftest_done(self,token):
        candidates=[self.journal.root/SELFTEST_DONE_FILENAME]
        if self.directory is not None:
            candidates.append(self.directory/SELFTEST_DONE_FILENAME)
        for path in candidates:
            if not path.is_file():
                continue
            try:
                data=json.loads(path.read_text(encoding='utf-8'))
            except (OSError,ValueError):
                continue
            if isinstance(data,dict) and data.get('token')==token:
                return path,data
        return None,None
    def observe(self,artifact,step):
        policy=DiagnosticPolicy(artifact.token,step['goals'],step['stable_seconds'])
        base_minimum=180 if artifact.data['trial_mode']=='gpu' else 0
        policy.minimum=max(base_minimum,int(getattr(self,'min_observe_seconds',0) or 0))
        hold_for_selftest=bool(getattr(self,'hold_for_selftest',False))
        selftest_hold_timeout=int(getattr(self,'selftest_hold_timeout',0) or 0)
        selftest_hold_logged=False
        selftest_done_logged=False
        start=time.monotonic();next_progress=0
        original_library_returned=False
        F12_ready=False
        console_status_response=False
        while time.monotonic()-start<step['observe_seconds']:
            self.check_stop();now=time.monotonic()-start
            for line in self.lines():
                policy.feed(line,now)
                if policy.live and 'SWEET RMI4: F12 page=' in line:F12_ready=True
                if (policy.live and getattr(self,'console_status_requested',False) and
                    re.search(r'VERMEER DEBUG: K70DBG004 events=\d+ tx=\d+ rx=\d+ log=\d+ dropped=\d+',line)):
                    console_status_response=True
                if policy.live and re.search(r'\|AegirPoster\| SWEET METAL LIBRARY END call=\d+ kind=bundle returned_nil=0 ',line):
                    original_library_returned=True
                if (policy.live and artifact.data.get('thread_sample_observation') and not getattr(self,'sample_requested',False) and
                    artifact.data['thread_sample_observation']['trigger']=='first_target_clear' and
                    re.search(r'\|AegirPoster\| SWEET RENDER TARGET BEGIN call=\d+ index=[0-7] format=\d+ load=2 part=clear ',line)):
                    self.request_sample(artifact)
            gesture=artifact.data.get('swipe_observation')
            if (policy.live and F12_ready and gesture and now>=gesture['after_seconds'] and
                not getattr(self,'swipe_requested',False)):
                self.journal.event('SWIPE_OBSERVATION_POINT',token=artifact.token,elapsed_seconds=now,F12_ready=True,current_LIVE=True)
                self.request_swipe(artifact)
            capture_after=artifact.data.get('screen_capture_after_seconds')
            if not getattr(self,'disable_auto_screen',False) and capture_after is not None and policy.live and now>=capture_after and not self.screen_attempted:
                self.journal.event('SCREEN_OBSERVATION_POINT',token=artifact.token,elapsed_seconds=now)
                try:self.screen(self.directory/'screens',artifact,100)
                except (Refuse,OSError,ValueError,subprocess.TimeoutExpired):
                    return Decision('STOP','SCREEN_EVIDENCE_MISSING'),policy.live
                now=time.monotonic()-start
                for line in self.lines():
                    policy.feed(line,now)
                    if policy.live and re.search(r'\|AegirPoster\| SWEET METAL LIBRARY END call=\d+ kind=bundle returned_nil=0 ',line):
                        original_library_returned=True
            sampling=artifact.data.get('thread_sample_observation',{})
            status=artifact.data.get('console_status_observation')
            if policy.live and status and now>=status['after_seconds'] and not getattr(self,'console_status_requested',False):
                self.request_console_status(artifact,policy.live)
            if (policy.live and original_library_returned and sampling.get('trigger')=='after_library_idle' and
                now>=sampling['after_seconds'] and not getattr(self,'sample_requested',False)):
                self.journal.event('THREAD_SAMPLE_OBSERVATION_POINT',token=artifact.token,elapsed_seconds=now,
                    original_library_returned=True,trigger='after_library_idle')
                self.request_sample(artifact)
            if policy.actual_watchdog is not None and policy.actual_watchdog!=artifact.watchdog:
                return Decision('STOP','WATCHDOG_CONFIG_MISMATCH'),policy.live
            result=policy.decision(now)
            if result.kind=='PASS' and status and not console_status_response:result=Decision('WAIT','CONSOLE_STATUS_RESPONSE_REQUIRED')
            if result.kind=='PASS' and artifact.data['trial_mode']=='owner':
                raw=(self.directory/'serial.raw.log').read_bytes().decode('ascii','replace')
                live_offset=raw.index('SWEET LOOP LIVE proto=1 token='+artifact.token)
                normalized=re.sub(r'\r?\n(?!SWEET|CRASH|Process|\||exec|IOK|MESA)','',raw[live_offset:])
                try:verify_owner_metadata(normalized)
                except (AssertionError,ValueError,IndexError):
                    return Decision('REVISE','OWNER_EVIDENCE_INCOMPLETE'),policy.live
            if result.kind=='PASS' and hold_for_selftest:
                marker_path,marker=self._read_selftest_done(artifact.token)
                if marker is not None:
                    if not selftest_done_logged:
                        self.journal.event('SELFTEST_DONE_DETECTED',token=artifact.token,elapsed_seconds=round(now,2),
                            verdict=marker.get('verdict'),marker=str(marker_path))
                        selftest_done_logged=True
                elif selftest_hold_timeout and now>=selftest_hold_timeout:
                    self.journal.event('SELFTEST_HOLD_TIMEOUT',token=artifact.token,elapsed_seconds=round(now,2),
                        timeout_seconds=selftest_hold_timeout)
                    return Decision('STOP','SELFTEST_HOLD_TIMEOUT'),policy.live
                else:
                    if not selftest_hold_logged:
                        self.journal.event('SELFTEST_HOLD_ACTIVE',token=artifact.token,elapsed_seconds=round(now,2),
                            observe_seconds=step['observe_seconds'],hold_timeout_seconds=selftest_hold_timeout or step['observe_seconds'])
                        selftest_hold_logged=True
                    result=Decision('WAIT','WAITING_FOR_SELFTEST')
            if result.kind!='WAIT':return result,policy.live
            if not policy.live:
                startup=self.startup_decision(artifact,now)
                if startup:return startup,False
            if self.capture_process.process.poll() is not None:
                return Decision('STOP','SERIAL_WORKER_EXITED'),policy.live
            if now>=next_progress:
                progress={'token':artifact.token,'elapsed_seconds':round(now,2),
                          'live':policy.live,'serial_bytes':(self.directory/'serial.raw.log').stat().st_size if (self.directory/'serial.raw.log').exists() else 0}
                if hold_for_selftest:
                    progress['waiting_for_selftest']=selftest_hold_logged and not selftest_done_logged
                write_json(self.journal.root/'progress.json',progress)
                next_progress=now+30
            time.sleep(.1)
        return Decision('STOP','OBSERVATION_INCOMPLETE'),policy.live

def main():
    p=argparse.ArgumentParser();p.add_argument('--bundle');p.add_argument('--directory')
    p.add_argument('--private-evidence');p.add_argument('--owner-evidence');p.add_argument('--ready-evidence')
    p.add_argument('--cpu-evidence');p.add_argument('--rpm-evidence');p.add_argument('--live',action='store_true')
    p.add_argument('--gles-evidence')
    p.add_argument('--native-evidence')
    p.add_argument('--png-evidence')
    p.add_argument('--disable-auto-screen',action='store_true',help='Disable periodic screen_capture_after_seconds and post-observe auto-screen when ui_selftest.py owns scanout')
    p.add_argument('--hold-for-selftest',action='store_true',help='Hold GOALS_STABLE fastboot return until ui_selftest.py writes selftest-done.json for this token (bounded by observe_seconds or --selftest-hold-timeout)')
    p.add_argument('--min-observe-seconds',type=int,default=0,help='Minimum observation seconds before GOALS_STABLE can trigger fastboot return (0 keeps default)')
    p.add_argument('--selftest-hold-timeout',type=int,default=0,help='Optional bounded timeout (seconds) for --hold-for-selftest; 0 uses plan observe_seconds')
    p.add_argument('--wait-before-guard',type=int,default=0)
    p.add_argument('--reset-no-debug-cdc-streak',action='store_true',help='Reset consecutive no_debug_cdc circuit-breaker streak after physical recovery')
    p.add_argument('--no-cooldown-wait',action='store_true',help='Refuse instead of waiting when post-no_debug_cdc cooldown is active')
    p.add_argument('--cdc-guard-state',default=None,help='Optional override path for the no_debug_cdc circuit-breaker JSON state file')
    p.add_argument('--cdc-cooldown-seconds',type=float,default=None,help='Optional override for post-no_debug_cdc cooldown duration in seconds')
    p.add_argument('--cdc-max-streak',type=int,default=None,help='Optional override for consecutive no_debug_cdc halt threshold')
    a=p.parse_args()
    if a.reset_no_debug_cdc_streak:
        breaker=CdcCircuitBreaker(
            state_path=a.cdc_guard_state,
            max_streak=a.cdc_max_streak,
            cooldown_seconds=a.cdc_cooldown_seconds,
        )
        reset_state=breaker.reset(reason='cli_reset')
        if not a.bundle and not a.directory:
            print(json.dumps({'cdc_circuit_breaker_reset':True,'state':reset_state}),flush=True);return 0
    if not a.bundle or not a.directory:
        p.error('--bundle and --directory are required unless --reset-no-debug-cdc-streak is used standalone')
    bundle=Path(a.bundle)
    assert a.wait_before_guard==0 or 30<=a.wait_before_guard<=120, 'Pre-guard wait must leave the full current-boot return budget'
    record=json.loads((bundle/'artifacts.json').read_text())['artifacts'][0]
    Artifact(record).validate();mode=record['trial_mode'];kernel=record['kernel_sha256']
    if a.live:
        from serial_worker import capture_binding
        assert record.get('serial_capture_binding')==capture_binding(record['token']), \
            'New live trial requires current serial capture binding before device operations'
        if mode=='gpu' and record.get('exception_observer'):
            assert record.get('process_log_binding',{}).get('revision')==1,'New GPU observer requires its source-bound process logging before device operations'
    config=verify_record(record)
    payload_proof=prove_payload(record)
    plan=json.loads((bundle/'plan.json').read_bytes())
    step_observe=plan['steps'][0]['observe_seconds']
    assert 0<=a.min_observe_seconds<step_observe, 'min-observe-seconds must be in [0, observe_seconds)'
    assert a.selftest_hold_timeout==0 or (a.hold_for_selftest and 1<=a.selftest_hold_timeout<=step_observe), \
        'selftest-hold-timeout requires --hold-for-selftest and must be in [1, observe_seconds]'
    if a.hold_for_selftest and plan.get('screen_capture_after_seconds') is not None:
        assert a.disable_auto_screen, '--hold-for-selftest with periodic auto-screen requires --disable-auto-screen'
    assert plan.get('screen_required',False)==('screen_snapshot_binding' in record), 'Plan screenshot requirement differs from the actual artifact'
    assert plan.get('screen_capture_after_seconds')==record.get('screen_capture_after_seconds'), 'Screenshot observation time differs'
    assert plan.get('native_grid_control')==record.get('native_grid_control'), 'Plan native grid control differs from the actual boot env'
    assert plan.get('console_status_observation')==record.get('console_status_observation'),'Console status plan differs'
    if 'swipe_observation' in record:
        assert mode=='gpu' and record['swipe_observation']==swipe_once_binding()
        assert record.get('screen_capture_after_seconds')==150 and not record.get('thread_sample_observation')
    if 'screen_capture_after_seconds' in record:
        assert mode=='gpu' and 'screen_snapshot_binding' in record
        checked_screen_capture_after(record['screen_capture_after_seconds'])
    if 'screen_snapshot_binding' in record:
        assert plan.get('camera_required') is False and plan.get('screen_timeout_seconds')==100
    if record.get('poster_startup_serial_only'):
        assert record['version']==WLED_VERSION and mode=='gpu' and plan.get('camera_required') is False
    proof=prerequisites(record,a)
    if record['version'] in (WLED_VERSION, LOG_VERSION, WLED_LANE_VERSION, WLED_STAGE2_VERSION, PERIPH_V740_VERSION) and mode=='private':
        assert plan.get('screen_required') is True, 'v731/v732/v733 private requires the single scanout observation'
    # Audit actual Mac compile inputs before any phone/COM/camera command.
    assert re.fullmatch('[0-9a-f]{64}',kernel)
    remote="import sys,json;sys.path.insert(0,'Desktop/ios-xperia-xz1c/tools');from diagnostic_candidate import audit;print(json.dumps(audit("+str(record['version'])+",kernel_sha='"+kernel+"')))"
    audit=subprocess.run([*mac_ssh_command(),'python3','-'],input=remote,capture_output=True,text=True,timeout=25)
    assert audit.returncode==0,audit.stdout+audit.stderr
    actual=json.loads(audit.stdout)
    assert actual['source_binding']==config['binding'] and actual['kernel_sha256']==kernel
    if 'ram_library_binding' in record:
        _,binding,ram=load_ram(record['ram_package'],record['ram_library_binding'])
        wanted=ram['frontend_build_binding']
        relative=Path(record['ram_package']).resolve().relative_to(ROOT).as_posix()+'/manifest.json'
        remote="import sys,json,hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');m=json.load(open(r/"+repr(relative)+"));b=m['frontend_build_binding'];s=b['source_files'];d=b['mesa_dependencies'];mb=Path(b.get('mesa_build_directory','build/mesa-ios'));assert not mb.is_absolute() and mb.parts[0]=='build' and '..' not in mb.parts;assert all(hashlib.sha256((r/'gpu/sweetgl'/p).read_bytes()).hexdigest()==h for p,h in s.items());assert all(hashlib.sha256((r/mb/p).read_bytes()).hexdigest()==h for p,h in d.items());print(json.dumps(b))"
        if wanted.get('Mesa_shader_compiler_overlay'):
            remote=remote.replace('print(json.dumps(b))',"sys.path.insert(0,str(r/'tools'));from mesa_compiler_overlay import verify as verify_compiler_overlay;ca=verify_compiler_overlay(r,b);print(json.dumps(dict(frontend_binding=b,compiler_overlay_audit=ca)))")
        if wanted.get('IR3_variant_cache'):
            spec=wanted['IR3_variant_cache']
            remote="import hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');sp="+repr(spec)+";assert hashlib.sha256((r/sp['patch']).read_bytes()).hexdigest()==sp['patch_sha256'];assert hashlib.sha256((r/sp['header']).read_bytes()).hexdigest()==sp['header_sha256'];assert all(hashlib.sha256((r/'deps/mesa'/p).read_bytes()).hexdigest()==h for p,h in sp['patched_sources'].items());assert hashlib.sha256((r/'deps/mesa/src/freedreno/ir3/lilac_ir3_variant_cache.h').read_bytes()).hexdigest()==sp['header_sha256'];"+remote
        if 'exception_observer' in ram:
            observer=ram['exception_observer']
            sources=observer.get('source_files',{observer['source']:observer['source_sha256']})
            if 'metal_resources' in ram:sources={**sources,**ram['metal_resources']['source_files']}
            remote="import hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');s="+repr(sources)+";assert all(hashlib.sha256((r/p).read_bytes()).hexdigest()==h for p,h in s.items());"+remote
        if ram.get('geocompat_build_binding'):
            geo=ram['geocompat_build_binding'];sources={**geo['source_files'],**geo.get('host_ancestry_decoder_sources',{})}
            helper=Path(relative).parent.as_posix()+'/georead.dylib'
            remote="import hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');s="+repr(sources)+";assert all(hashlib.sha256((r/p).read_bytes()).hexdigest()==h for p,h in s.items());assert hashlib.sha256((r/"+repr(helper)+").read_bytes()).hexdigest()=="+repr(geo['library_sha256'])+";"+remote
        if ram.get('wallpaper_shim_binding'):
            wshim=ram['wallpaper_shim_binding'];sources=wshim['source_files']
            shim_path=Path(relative).parent.as_posix()+'/wallpaper_shim.dylib'
            remote="import hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');s="+repr(sources)+";assert all(hashlib.sha256((r/p).read_bytes()).hexdigest()==h for p,h in s.items());assert hashlib.sha256((r/"+repr(shim_path)+").read_bytes()).hexdigest()=="+repr(wshim['library_sha256'])+";"+remote
        if ram.get('gallium_metal_resources'):
            gmr=ram['gallium_metal_resources'];sources=gmr['source_files']
            mr_path=Path(relative).parent.as_posix()+'/MetalResources.dylib'
            remote="import hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');s="+repr(sources)+";assert all(hashlib.sha256((r/p).read_bytes()).hexdigest()==h for p,h in s.items());assert hashlib.sha256((r/"+repr(mr_path)+").read_bytes()).hexdigest()=="+repr(gmr['library_sha256'])+";"+remote
        if ram.get('quiet_stub_binding'):
            qstub=ram['quiet_stub_binding'];sources=qstub['source_files']
            qs_path=Path(relative).parent.as_posix()+'/quiet_stub.dylib'
            remote="import hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');s="+repr(sources)+";assert all(hashlib.sha256((r/p).read_bytes()).hexdigest()==h for p,h in s.items());assert hashlib.sha256((r/"+repr(qs_path)+").read_bytes()).hexdigest()=="+repr(qstub['library_sha256'])+";"+remote
        if ram.get('quiet_cfg'):
            qcfg=ram['quiet_cfg'];qc_path=Path(relative).parent.as_posix()+'/quiet.cfg'
            remote="import hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');assert hashlib.sha256((r/"+repr(qc_path)+").read_bytes()).hexdigest()=="+repr(qcfg['sha256'])+";"+remote
        if record.get('quiet_cfg_binding'):
            assert ram.get('quiet_cfg')==record['quiet_cfg_binding'] and ram.get('quiet_stub_alias_q_verified') is True, 'RAM quiet.cfg/quiet_stub binding mismatch'
        if ram.get('gallium_cfg'):
            gcfg=ram['gallium_cfg'];gc_path=Path(relative).parent.as_posix()+'/gallium.cfg'
            remote="import hashlib;from pathlib import Path;r=Path('Desktop/ios-xperia-xz1c');assert hashlib.sha256((r/"+repr(gc_path)+").read_bytes()).hexdigest()=="+repr(gcfg['sha256'])+";"+remote
        if record.get('gallium_cfg_binding'):
            assert ram.get('gallium_cfg')==record['gallium_cfg_binding'], 'RAM gallium.cfg binding mismatch'
        check=subprocess.run([*mac_ssh_command(),'python3','-'],input=remote,capture_output=True,text=True,timeout=25)
        assert check.returncode==0,check.stdout+check.stderr
        returned=json.loads(check.stdout)
        if wanted.get('Mesa_shader_compiler_overlay'):
            assert returned['frontend_binding']==wanted
            compiled=returned['compiler_overlay_audit']
            assert compiled['actual_sources_checked']==4 and compiled['actual_ARM64_objects_checked']==3
            assert compiled['actual_archives_checked']==len(wanted['mesa_dependencies']) and compiled['original_archives_unchanged']
            payload_proof['Mesa_shader_compiler_overlay_audit']=compiled
        else:assert returned==wanted
    if not a.live:print('OFFLINE: stage gates, artifact and '+str(actual['audited_sources'])+' actual Mac sources/kernel verified');return 0
    directory=Path(a.directory).resolve()
    assert directory.is_relative_to(Path(os.environ['TEMP']).resolve()) and not directory.exists()
    directory.mkdir();write_json(directory/'stage-inputs.json',vars(a))
    write_json(directory/'prerequisites.json',proof)
    write_json(directory/'payload-audit.json',payload_proof)
    (directory/'source-audit.log').write_text(audit.stdout+audit.stderr)
    journal=Journal(directory);lock=LiveLock(directory/'device.lock');ops=DiagnosticOps(journal)
    ops.wait_before_guard_seconds=a.wait_before_guard
    ops.cdc_breaker=CdcCircuitBreaker(
        state_path=a.cdc_guard_state,
        max_streak=a.cdc_max_streak,
        cooldown_seconds=a.cdc_cooldown_seconds,
    )
    ops.no_cooldown_wait=a.no_cooldown_wait
    ops.min_observe_seconds=a.min_observe_seconds
    ops.hold_for_selftest=a.hold_for_selftest
    ops.selftest_hold_timeout=a.selftest_hold_timeout
    if a.disable_auto_screen:
        ops.disable_auto_screen=True
        plan=dict(plan)
        plan.pop('screen_capture_after_seconds',None)
        plan['screen_required']=False
        journal.event('AUTO_SCREEN_DISABLED',reason='ui_selftest_owns_scanout',original_capture_after=record.get('screen_capture_after_seconds'))
    if a.hold_for_selftest:
        journal.event('SELFTEST_HOLD_CONFIGURED',token=record['token'],min_observe_seconds=a.min_observe_seconds,
            hold_timeout_seconds=a.selftest_hold_timeout or step_observe)
    write_json(directory/'owner.json',{'pid':os.getpid(),'token':record['token'],'mode':mode,'max_cycles':1})
    print('RUN_DIR='+str(directory),flush=True);print(json.dumps({k:record[k] for k in ('token','kernel_sha256','sha256','trial_mode')}),flush=True)
    try:
        rows=execute(plan,{record['id']:record},ops,journal)
    finally:ops.close();lock.close()
    if rows and rows[-1]['result']=='PASS':
        proof=verify(directory,mode,kernel,record['version'])
        write_json(directory/'actual-evidence.json',proof)
        if record['version']==WLED_VERSION and mode=='private':
            from lilac_wled_evidence import inspect as inspect_wled
            wled=inspect_wled(directory,record['sha256'])
            write_json(Path(directory)/'wled-evidence.json',wled)
            print(json.dumps({'wled_sample':wled['sample'],'optical_panel_verified':False},indent=2),flush=True)
        if record['version']==WLED_LANE_VERSION and mode=='private':
            from wled_lane_evidence import inspect_run as inspect_wled_lane
            lane_report=inspect_wled_lane(directory,record['sha256'])
            write_json(Path(directory)/'wled-lane-evidence.json',lane_report)
            print(json.dumps({'stage2_gate':lane_report['stage2_gate'],'optical_panel_verified':False},indent=2),flush=True)
        print(json.dumps(proof,indent=2),flush=True);return 0
    print(json.dumps(rows,indent=2),flush=True);return 1
if __name__=='__main__':raise SystemExit(main())
