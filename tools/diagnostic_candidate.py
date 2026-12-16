"""Canonical versioned diagnostic source/kernel bindings; no device operations."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MEMORY_SOURCE = 'iokit/Kernel/IOMemoryDescriptor.cpp'
MEMORY_BASE = '9963ef1a82cfe5e1bfca797c17c686c54eeea6e631ed349babfc80ac8c824379'
PATCHES = {725: 'lilac-surface-diagnostics.patch', 726: 'lilac-surface-memref-diagnostics.patch',727:'lilac-surface-readonly.patch',728:'lilac-surface-region64.patch',729:'lilac-console-snapshot.patch',730:'lilac-scanout-snapshot.patch'}
WLED_VERSION = 731
LOG_VERSION = 732
WLED_LANE_VERSION = 733
WLED_STAGE2_VERSION = 739
PERIPH_V740_VERSION = 740
LOG_BUILD = 'build/log-tickets-r1-20261127/link'
LOG_KERNEL_SHA = 'f1d485a4f0306bcef003783ea9b2338188a6c8b65a4300fb207acbb15e9b387b'
LOG_REPORT = 'reproducibility/log-tickets-linked-candidate-20261127.json'
WLED_LANE_BUILD = 'build/wled-lane-v733-r2-20261205'
WLED_LANE_KERNEL_SHA = 'a6ac015d335661b29616daad85f069d6ee7ff1263543a14a69a3920c8f8704cc'
WLED_LANE_REPORT = 'reproducibility/wled-lane-linked-candidate-20261205.json'
WLED_LANE_MARKER = b'SWEET WLED LANES BEGIN token='
WLED_STAGE2_BUILD = 'build/wave2-stage2-v739-r2-20261205'
WLED_STAGE2_KERNEL_SHA = '91d10a6e11eee6c2cc49525bdb77142fa62c58afaddc426f5ec16ab8e409a30b'
WLED_STAGE2_REPORT = 'reproducibility/wled-stage2-linked-candidate-20261205.json'
WLED_STAGE2_MARKER = b'SWEET BACKLIGHT: AppleARMBacklight registered'
PERIPH_V740_BUILD = 'build/v740-kernel-r1-20261207'
PERIPH_V740_KERNEL_SHA = '3acb80dfeaaefd31488b8ea9b5918f6e72b880809ea8d54bd1f64891174c3549'
PERIPH_V740_R2_BUILD = 'build/v740-r2-kernel-r1-20261207'
PERIPH_V740_R2_KERNEL_SHA = '4cd00fc5547e3703f0184efd21963f6da70fb898825495ed9ee1459a9997ff8c'
PERIPH_V740_R3_BUILD = 'build/v740-r3-kernel-r1-20261208'
PERIPH_V740_R3_KERNEL_SHA = '734f8194356751240f00a99febfa8dabbb8fddb6d876f565d1e9862167174fc1'
PERIPH_V741_BUILD = 'build/v741-kernel-r1-20261208'
PERIPH_V741_KERNEL_SHA = 'bf35e643dd2a6402a8085c378d8af540258ac187a93d5e60c218a7f6d8bd8c3b'
PERIPH_V741_F1_MARKER = b'SWEET FB BL SYNC:'
PERIPH_V741_F2_MARKER = b'SWEET HALL V741:'
PERIPH_V742_BUILD = 'build/v742-kernel-r1-20261209'
PERIPH_V742_KERNEL_SHA = '23ccc3ebcff851c58319f48c37563b9524f6d7e47947c21f622e67b4c11e3c08'
PERIPH_V742_F1_MARKER = b'SWEET TSENS V742:'
PERIPH_V743_BUILD = 'build/v743-kernel-r1-20261209'
PERIPH_V743_KERNEL_SHA = 'ed0297fbe576862a3d3709e8e5c4236010f2e77cccb674c571867d2572593819'
PERIPH_V743_R2_BUILD = 'build/v743-kernel-r2-20261209'
PERIPH_V743_R2_KERNEL_SHA = 'f087ed879d3c8eb01930848868c1c1351627e25dcdf7ce951cd13181e2f867d0'
PERIPH_V743_R3_BUILD = 'build/v743-kernel-r3-20261209'
PERIPH_V743_R3_KERNEL_SHA = '65e3495a8074967993cdffafbb5d8938b06b825ff010057ea12d117cf706fd96'
PERIPH_V743_F1_MARKER = b'SWEET CPUFREQ V743'
PERIPH_V744_BUILD = 'build/v744-kernel-20261209'
PERIPH_V744_KERNEL_SHA = '78b98c52fcabc525a8269c4201ba2e79cb748239d3a31082a6defdfef099e970'
PERIPH_V744_F1_MARKER = b'SWEET PWRTELE V744:'
PERIPH_V745_BUILD = 'build/v745-kernel-20261209'
PERIPH_V745_KERNEL_SHA = 'cb6505d4bed1994e1398ec1719797e72a186c1c6453c43a6d14462736f44c90a'
PERIPH_V745_F1_MARKER = b'SWEET PMICRTC V745:'
PERIPH_V745_R2_BUILD = 'build/v745-kernel-r2-20261209'
PERIPH_V745_R2_KERNEL_SHA = '2d7a84622b5e0378e7fe69258fbef70a34eb629ff771a7ff7404ac35a151eebf'
PERIPH_V745_R2_DIAG_MARKER = b'd=r%u:%02x/%02x/%02x'
PERIPH_V746_BUILD = 'build/v746-kernel-20261209'
PERIPH_V746_KERNEL_SHA = 'fad88d0b3614db9a2a6d6982cff3ddd3738b79addad82f99c01faff57ec1bb53'
PERIPH_V746_F1_MARKER = b'SWEET VREG V746:'
PERIPH_V747_BUILD = 'build/v747-kernel-20261209'
PERIPH_V747_KERNEL_SHA = '838b53b4ad5b67cefdbbc1831606b7faa882f672a45dd23e951e010b8ebb926b'
PERIPH_V747_F1_MARKER = b'SWEET PMICGPIO V747:'
PERIPH_V748_BUILD = 'build/v748-kernel-20261209'
PERIPH_V748_KERNEL_SHA = '5d830f835f815750550ae8dcce0b96b58083e63c6b1f723eca1f3d627dce63a9'
PERIPH_V748_F1_MARKER = b'SWEET VADC V748:'
PERIPH_V749_BUILD = 'build/v749-kernel-20261209'
PERIPH_V749_KERNEL_SHA = 'e68112890162719b2625d346a1e15273afd8721cd50e303987ca1cb3c81650f2'
PERIPH_V749_F1_MARKER = b'SWEET TEMPALARM V749:'
PERIPH_V750_BUILD = 'build/v750-kernel-20261210'
PERIPH_V750_KERNEL_SHA = '287ab90e45965ddc6efc2ea49157693edef77593a192ccd16e9e89b6a271a9a7'
PERIPH_V750_F1_MARKER = b'SWEET COINCELL V750:'
PERIPH_V751_BUILD = 'build/v751-kernel-20261210'
PERIPH_V751_KERNEL_SHA = '1cb8cbf4147b16c2bad9c77e78bd409404d2431e52f20654f8204dfb187fce5e'
PERIPH_V751_F1_MARKER = b'SWEET REVID V751:'
PERIPH_V752_BUILD = 'build/v752-kernel-20261210'
PERIPH_V752_KERNEL_SHA = '6e57d31efd3a51c60b6c54df4a2e573c4dd282ab219117baf522dd06f21bd436'
PERIPH_V752_F1_MARKER = b'SWEET BCL V752:'
PERIPH_V753_BUILD = 'build/v753-kernel-20261210'
PERIPH_V753_KERNEL_SHA = '7ea76bf202cf0dbdf6375dde5374bb931b97a3b458e1a29bd56fabac6b4acf48'
PERIPH_V753_F1_MARKER = b'SWEET TYPEC V753:'
PERIPH_V754_BUILD = 'build/v754-kernel-20261210'
PERIPH_V754_KERNEL_SHA = 'b8a674636a2f1dd73bfd755cd5c764a30bf90138d35d55b732c8eda436462bad'
PERIPH_V754_F1_MARKER = b'SWEET FLASH V754:'
PERIPH_V755_BUILD = 'build/v755-kernel-20261210'
PERIPH_V755_KERNEL_SHA = 'a9350a7118bd7a63080e228e39563b1c252a4296dc3c37ca5d6411fe0dd73396'
PERIPH_V755_F1_MARKER = b'SWEET BATIF V755:'
PERIPH_V756_BUILD = 'build/v756-kernel-20261210'
PERIPH_V756_KERNEL_SHA = 'c4560315e0e2a265bb0dbadb47cd7e1c575d3e5f1ab15217447b8731a00d62ef'
PERIPH_V756_F1_MARKER = b'SWEET DCIN V756:'
PERIPH_V757_BUILD = 'build/v757-kernel-20261210'
PERIPH_V757_KERNEL_SHA = 'e129bf5bbbecd4d0cbd5e0a216b5e4d2402359a566b7a40d05e3e950ef4e7185'
PERIPH_V757_F1_MARKER = b'SWEET CHGR V757:'
PERIPH_V758_BUILD = 'build/v758-kernel-20261210'
PERIPH_V758_KERNEL_SHA = '01a65d50a5e642566978186cfd01ec8e3b6ac6b6b69a64d029e468b2dff3e3bc'
PERIPH_V758_F1_MARKER = b'SWEET RRADC V758:'
PERIPH_V759_BUILD = 'build/v759-kernel-20261210'
PERIPH_V759_KERNEL_SHA = 'ff8ba0a7810b3e6f0bb1d06194b87960223c118f4c4674f8732bb79f3d9acf5e'
PERIPH_V759_F1_MARKER = b'SWEET PON V759:'
PERIPH_V760_BUILD = 'build/v760-kernel-20261210'
PERIPH_V760_KERNEL_SHA = '419355801a13ef1a9df7aa5d46a782be92a1babceddf4531c56f3326c9600862'
PERIPH_V760_F1_MARKER = b'SWEET PDPHY V760:'
PERIPH_V761_BUILD = 'build/v761-kernel-20261210'
PERIPH_V761_KERNEL_SHA = '049d862d956a73d69e43c3f4fb1ae496ca2b262e98c51dc0d5107ab043521149'
PERIPH_V761_F1_MARKER = b'SWEET WLED V761:'
PERIPH_V762_BUILD = 'build/v762-kernel-20261210'
PERIPH_V762_KERNEL_SHA = 'b93f449be85390eaa591d2cbae794601484c52b9497920d2beee338bc04b0a04'
PERIPH_V762_F1_MARKER = b'SWEET LPG V762:'
PERIPH_V763_BUILD = 'build/v763-kernel-20261210'
PERIPH_V763_KERNEL_SHA = '688fd461472f81406d139fef9c4656f3721c12d4b070223cd23fa918ecfc5cb6'
PERIPH_V763_F1_MARKER = b'SWEET QNOVO V763:'
PERIPH_V764_BUILD = 'build/v764-kernel-20261211'
PERIPH_V764_KERNEL_SHA = '272fab32bef4cd2125eedf2c1d8c3d704f6c28f86a9ed81e63f9466ca55cbe9f'
PERIPH_V764_F1_MARKER = b'SWEET MISC V764:'
PERIPH_V765_BUILD = 'build/v765-kernel-20261211'
PERIPH_V765_KERNEL_SHA = '34caa68b6ccd102834e06dc077a2d915196840d2b8ec98058fd6a0112eab1718'
PERIPH_V765_F1_MARKER = b'SWEET PMIPON V765:'
PERIPH_V766_BUILD = 'build/v766-kernel-20261212'
PERIPH_V766_KERNEL_SHA = '5d9e948cf659e9ca6bb553ee7d4532f83a2ad4b10da1a73adbbe6e8e67233e17'
PERIPH_V766_F1_MARKER = b'SWEET SMBMISC V766:'
PERIPH_V767_BUILD = 'build/v767-kernel-20261212'
PERIPH_V767_KERNEL_SHA = '9a428deced4d475739a2b167969a9abb3e91556031ee8faa5d6b38c5e69467b0'
PERIPH_V767_F1_MARKER = b'SWEET OTG V767:'
PERIPH_V768_BUILD = 'build/v768-kernel-20261212'
PERIPH_V768_KERNEL_SHA = 'd138780d97217fe1a2075d48d5280b9943c294afd4d73fd35c250c20a40fa551'
PERIPH_V768_F1_MARKER = b'SWEET PM8005GPIO V768:'
PERIPH_V769_BUILD = 'build/v769-kernel-20261212'
PERIPH_V769_KERNEL_SHA = '8ad7204032b2e37b49b2cc836e0e9c1bf1b3fb7d495d0a7a2d34895a5375da6c'
PERIPH_V769_F1_MARKER = b'SWEET ADCTM V769:'
PERIPH_V770_BUILD = 'build/v770-kernel-20261212'
PERIPH_V770_KERNEL_SHA = '7f5690fd7f0fd50ef89d5ed47240f561be98cf891e4bef325647cffdcbcfc1e0'
PERIPH_V770_F1_MARKER = b'SWEET LPGLUT V770:'
PERIPH_V770P1_BUILD = 'build/v770p1-kernel-20261212'
PERIPH_V770P1_KERNEL_SHA = 'bc70dadf0f8151206bab150df02bff865c86fed3f6820153a16861f871c95f8e'
PERIPH_V770P1_PANIC_MARKER = b'SWEET_PANIC_WAIT'
PERIPH_V770P2_BUILD = 'build/v770p2-kernel-20261212'
PERIPH_V770P2_KERNEL_SHA = '36bc1e81b4bcc4104b0a3047e6f07a5bdb2bea66f7edb3a0c4cf101a2ba3bb6a'
PERIPH_V770P2_EARLY_CDC_MARKER = b'SWEET_EARLY_CDC'
PERIPH_V770P2_PSCI_HALT_MARKER = b'SWEET_PSCI_HALT'
PERIPH_V770P3_BUILD = 'build/v770p3-kernel-20261212'
PERIPH_V770P3_KERNEL_SHA = 'd5aa25caa216759a735dae8ae50ad785264e2191e11ca648c2e7e42161dcf7b7'
PERIPH_V770P3_STAGE_MARKER = b'SWEET_BOOT_STAGE: pre_iokit'
PERIPH_V770P4_BUILD = 'build/v770p4-kernel-20261213'
PERIPH_V770P4_KERNEL_SHA = '11e6cb4b32951f1c48c06b8fe4a0f9f1227fc44aafb40c5b39c31267ad02f7e7'
PERIPH_V770P4_FB_MARKER = b'sweetfbdiag'
PERIPH_V770P5_BUILD = 'build/v770p5-kernel-20261213'
PERIPH_V770P5_KERNEL_SHA = '13ab55b9cf5ec8ed882a7c7c0774900b1bf234c0a4b242650742d23c51c89d84'
PERIPH_V770P5_SYNC_MARKER = b'pre_wdt_map'
PERIPH_V771_BUILD = 'build/v771-kernel-20261213'
PERIPH_V771_KERNEL_SHA = 'f845039429e765177712268e79d1989002175debd5b971f19ce9eb9517dbe0fe'
PERIPH_V771_F1_MARKER = b'SWEET FGMEMIF V771:'
PERIPH_V772_BUILD = 'build/v772-kernel-20261213'
PERIPH_V772_KERNEL_SHA = '1fc753fd7d105785ce30651a0a27b0cc67935c97166c13ebcc29516b86f95e7b'
PERIPH_V772_F1_MARKER = b'SWEET FGBATTSOC V772:'
PERIPH_V773_BUILD = 'build/v773-kernel-20261214'
PERIPH_V773_KERNEL_SHA = '085b7a5ed0dabc09bdb634904eb02840ac410d917113ec049a745f9f7ea82270'
PERIPH_V773_F1_MARKER = b'SWEET FGBATTINFO V773:'
PERIPH_V774_BUILD = 'build/v774-kernel-20261214'
PERIPH_V774_KERNEL_SHA = '1d5449894563d676e4c8b05fe6f071733ab4a8983a8b0c9c175136e2d08d2dee'
PERIPH_V774_F1_MARKER = b'SWEET PM8005S1 V774:'
PERIPH_V775_BUILD = 'build/v775-kernel-20261214'
PERIPH_V775_KERNEL_SHA = '4fe3c57c1e2863d0f28974861fbd150a04f9e8446fb68c75ac72561067bc286e'
PERIPH_V775_F1_MARKER = b'SWEET PM8005TA V775:'
PERIPH_V783_BUILD = 'build/v783-kernel-20261217'
PERIPH_V783_KERNEL_SHA = 'b113371f110890857299b1abd0cf51db0411f3a66340315ce87980822c0a724b'
PERIPH_V783_F1_MARKER = b'SWEET PMI8998HAP V783:'
PERIPH_V784_BUILD = 'build/v784-kernel-20261217'
PERIPH_V784_KERNEL_SHA = 'bbcb3c00c9e6ac640f152994275609bad5bcfcaf568c3189c6d5dced4ca2ee76'
PERIPH_V784_F1_MARKER = b'SWEET PM8998GPIO2 V784:'
PERIPH_V785_BUILD = 'build/v785-kernel-20261217'
PERIPH_V785_KERNEL_SHA = 'de3c9ca770d247c33d35f5371172eba9fa12df53c30852410a5dd6b40a25c8b6'
PERIPH_V785_F1_MARKER = b'SWEET PM8998GPIO7 V785:'
PERIPH_V786_BUILD = 'build/v786-kernel-20261217'
PERIPH_V786_KERNEL_SHA = 'e213b4242d4cfc7e9a749cbca5fbc718fb76b1c663bf557023262b805ba06921'
PERIPH_V786_F1_MARKER = b'SWEET PM8998GPIO8 V786:'
PERIPH_V787_BUILD = 'build/v787-kernel-20261217'
PERIPH_V787_KERNEL_SHA = '6077acd779635172815f45cfe1b561a3749d2651d123dee8543bad6a9d503d99'
PERIPH_V787_F1_MARKER = b'SWEET PM8998GPIO9 V787:'
PERIPH_V740_REPORT = 'reproducibility/v740-kernel-r1-offline-verification-20261207.json'
PERIPH_V740_MARKER = b'SWEET PERIPH V740:'
WLED_BUILD = 'build/lilac-wled-isolated-link-r3-20261124'
WLED_KERNEL_SHA = '15fd8eee111bc880b9b54aeee284f9dc91cd2b7dbbbe302dc944b00d8d2d3e69'
WLED_LINK_PROOF_SHA = '933c7d0bd9ece16e86f26992a8df13cc95c9e91d0c72fdf6fb8e0a8409a319ad'
WLED_SOURCES = {
    'iokit/Kernel/arm/SweetFramebufferScreenRuntime.h': '2c566a962d61e7b8aebfc88be54d496878821a4c0f5bb439f505198b16adfba2',
    'iokit/Kernel/arm/LilacWledSnapshot.h': '77c51e06bd55d6752c215f36a4e5346840ea631d662fdf199b9f03a82799fd0d',
    'iokit/Kernel/arm/LilacWledScreenProbe.h': '35c4ae4e9815daa479e8f429d991700d72528fe67405d8ca4710fb176c510ef0',
}
WLED_MARKER = b'SWEET WLED SAMPLE token='


def sha(data):
    return hashlib.sha256(data).hexdigest()


def configuration(version):
    if type(version) is int and version == PERIPH_V740_VERSION:
        base = configuration(WLED_STAGE2_VERSION)
        raw = (ROOT / PERIPH_V740_REPORT).read_bytes()
        m = json.loads(raw)
        assert m['version'] == PERIPH_V740_VERSION and m['base_version'] == WLED_STAGE2_VERSION
        assert m['kernel']['sha256'] == PERIPH_V740_KERNEL_SHA and m['kernel']['bytes'] == 20761872
        assert m['audit_verdict'] == 'PASS' and m['audit_checks_passed'] == '13/13'
        assert m['frozen_boundary']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
        assert m['frozen_boundary']['SweetGPU.cpp']['bytes_changed'] == 0
        assert m['frozen_boundary']['xnu/lilac-current.patch']['bytes_changed'] == 0
        assert m['frozen_boundary']['frozen_objects_reused_unchanged'] == 1108
        binding = {**base['binding'], 'version': PERIPH_V740_VERSION, 'manifest_sha256': sha(raw),
                   'base_manifest_sha256': base['binding']['manifest_sha256'],
                   'v740_build_manifest_sha256': m['artifacts']['v740-build-manifest.json']['sha256'],
                   'v740_macho_audit_sha256': m['artifacts']['v740-macho-audit.json']['sha256']}
        return {'manifest': m, 'binding': binding, 'kernel_sha256': PERIPH_V740_KERNEL_SHA,
                'source_hashes': dict(base['source_hashes']),
                'changed_sources': list(m['incremental_targets']), 'stage': ROOT / PERIPH_V740_BUILD}
    if type(version) is int and version == WLED_STAGE2_VERSION:
        base = configuration(LOG_VERSION)
        raw = (ROOT / WLED_STAGE2_REPORT).read_bytes()
        m = json.loads(raw)
        assert m['version'] == WLED_STAGE2_VERSION and m['kernel_sha256'] == WLED_STAGE2_KERNEL_SHA and m['base_kernel_sha256'] == LOG_KERNEL_SHA
        assert m['wled_stage2_conservative_dimming'] and m['frozen_sources_and_objects_preserved']
        assert m['verified_ceiling'] == 2048 and m['min_duty'] == 16
        binding = {**base['binding'], 'version': WLED_STAGE2_VERSION, 'manifest_sha256': sha(raw),
                   'base_manifest_sha256': base['binding']['manifest_sha256'],
                   'stage2_link_manifest_sha256': m['link_manifest_sha256']}
        return {'manifest': m, 'binding': binding, 'kernel_sha256': WLED_STAGE2_KERNEL_SHA,
                'source_hashes': {**base['source_hashes'], **m['source_overrides']},
                'changed_sources': list(m['source_overrides']), 'stage': ROOT / WLED_STAGE2_BUILD}
    if type(version) is int and version == WLED_LANE_VERSION:
        base = configuration(LOG_VERSION)
        raw = (ROOT / WLED_LANE_REPORT).read_bytes()
        m = json.loads(raw)
        assert m['version'] == WLED_LANE_VERSION and m['kernel_sha256'] == WLED_LANE_KERNEL_SHA and m['base_kernel_sha256'] == LOG_KERNEL_SHA
        assert m['read_only_wled_lane_observer'] and m['frozen_sources_and_objects_preserved']
        binding = {**base['binding'], 'version': WLED_LANE_VERSION, 'manifest_sha256': sha(raw),
                   'base_manifest_sha256': base['binding']['manifest_sha256'],
                   'lane_link_manifest_sha256': m['link_manifest_sha256']}
        return {'manifest': m, 'binding': binding, 'kernel_sha256': WLED_LANE_KERNEL_SHA,
                'source_hashes': {**base['source_hashes'], **m['source_overrides']},
                'changed_sources': list(m['source_overrides']), 'stage': ROOT / WLED_LANE_BUILD}
    if type(version) is int and version == LOG_VERSION:
        base=configuration(WLED_VERSION);raw=(ROOT/LOG_REPORT).read_bytes();m=json.loads(raw)
        assert m['version']==LOG_VERSION and m['kernel_sha256']==LOG_KERNEL_SHA and m['base_kernel_sha256']==WLED_KERNEL_SHA
        assert m['logging_only'] and m['RPC_callback_tail_exact']
        assert set(m['source_overrides'])=={'bsd/dev/vermeer_debug.c','bsd/dev/SweetLogTickets.h'}
        binding={**base['binding'],'version':LOG_VERSION,'manifest_sha256':sha(raw),
                 'base_manifest_sha256':base['binding']['manifest_sha256'],
                 'logger_link_manifest_sha256':m['link_manifest_sha256'],'logger_overlay_manifest_sha256':m['overlay_manifest_sha256']}
        return {'manifest':m,'binding':binding,'kernel_sha256':LOG_KERNEL_SHA,
                'source_hashes':{**base['source_hashes'],**m['source_overrides']},
                'changed_sources':list(m['source_overrides']),'stage':ROOT/LOG_BUILD}
    if type(version) is int and version == WLED_VERSION:
        base = configuration(730)
        raw = (ROOT / 'reproducibility/lilac-wled-isolated-link-20261124.json').read_bytes()
        manifest = json.loads(raw)
        assert manifest['candidate_kernel_sha256'] == WLED_KERNEL_SHA
        assert manifest['link_proof_sha256'] == WLED_LINK_PROOF_SHA
        binding = {**base['binding'], 'version': version, 'manifest_sha256': sha(raw),
                   'base_manifest_sha256': base['binding']['manifest_sha256'],
                   'link_proof_sha256': WLED_LINK_PROOF_SHA}
        return {'manifest': manifest, 'binding': binding, 'kernel_sha256': WLED_KERNEL_SHA,
                'source_hashes': {**base['source_hashes'], **WLED_SOURCES},
                'changed_sources': list(WLED_SOURCES), 'stage': ROOT / WLED_BUILD}
    assert type(version) is int and version in PATCHES, 'Unsupported diagnostic version'
    path = ROOT / f'reproducibility/surface-diag-v{version}.json'
    raw = path.read_bytes(); manifest = json.loads(raw)
    assert manifest['version'] == version
    patch_hashes = {}
    for number in sorted(PATCHES):
        if number > version: continue
        m = json.loads((ROOT / f'reproducibility/surface-diag-v{number}.json').read_bytes())
        name = PATCHES[number]
        digest = sha((ROOT / 'xnu' / name).read_bytes())
        assert digest == m['patch_sha256'], name
        patch_hashes[name] = digest
    baseline = json.loads((ROOT / 'reproducibility/source-lock.json').read_bytes())
    first = json.loads((ROOT / 'reproducibility/surface-diag-v725.json').read_bytes())
    assert first['before_sha256'] == baseline['audited_xnu_files'][first['source']]
    expected = dict(baseline['audited_xnu_files'])
    expected[first['source']] = first['after_sha256']
    expected[MEMORY_SOURCE] = MEMORY_BASE
    changed = [first['source']]
    if version >= 726:
        second=json.loads((ROOT/'reproducibility/surface-diag-v726.json').read_bytes())
        manifest_726=second
        assert manifest_726['source'] == MEMORY_SOURCE and manifest_726['before_sha256'] == MEMORY_BASE
        expected.update(manifest_726['overrides']); changed.append(MEMORY_SOURCE)
    if version == 726:
        assert manifest['source'] == MEMORY_SOURCE and manifest['before_sha256'] == MEMORY_BASE
        assert manifest['overrides'][first['source']] == first['after_sha256']
        assert manifest['overrides'][MEMORY_SOURCE] == manifest['after_sha256']
        assert set(manifest['overrides']) == {first['source'], MEMORY_SOURCE}
        expected.update(manifest['overrides'])
    if version >= 727:
        third=json.loads((ROOT/'reproducibility/surface-diag-v727.json').read_bytes())
        assert third['base_version']==726
        assert third['overrides'][MEMORY_SOURCE]==second['after_sha256']
        assert set(third['changed_sources'])==set(third['overrides'])-{MEMORY_SOURCE}
        expected.update(third['overrides'])
        changed=sorted(set(changed+third['changed_sources']))
    if version>=728:
        fourth=json.loads((ROOT/'reproducibility/surface-diag-v728.json').read_bytes())
        assert fourth['base_version']==727 and fourth['before_sha256']==third['overrides'][fourth['source']]
        assert fourth['overrides'][fourth['source']]==fourth['after_sha256']
        assert all(h==third['overrides'][p] for p,h in fourth['overrides'].items() if p!=fourth['source'])
        expected.update(fourth['overrides'])
    if version>=729:
        fifth=json.loads((ROOT/'reproducibility/surface-diag-v729.json').read_bytes())
        assert fifth['base_version']==728 and fifth['logging_only'] and fifth['GPU_allocator_SCM_PON_RPC_VM_code_unchanged']
        assert set(fifth['base_sources'])==set(fifth['changed_sources'])=={'bsd/dev/vermeer_debug.c','bsd/dev/vermeer_log_ring.h'}
        assert all(fifth['overrides'][p]==h for p,h in fourth['overrides'].items())
        expected.update(fifth['overrides']);changed=fifth['changed_sources']
    if version>=730:
        source='iokit/Kernel/arm/SweetFramebuffer.cpp'
        headers={source,'iokit/Kernel/arm/SweetFramebufferScreen.h','iokit/Kernel/arm/SweetFramebufferScreenRuntime.h'}
        assert manifest['base_version']==729 and manifest['read_only_scanout_snapshot'] and manifest['GPU_allocator_SCM_PON_RPC_VM_code_unchanged']
        assert set(manifest['base_sources'])=={source} and set(manifest['changed_sources'])==headers
        assert manifest['prior_actual_sources'][source]==baseline['audited_xnu_files'][source]
        assert all(manifest['overrides'][p]==h for p,h in fifth['overrides'].items())
        assert set(manifest['overrides'])==set(fifth['overrides'])|headers
        expected.update(manifest['overrides']);changed=manifest['changed_sources']
    binding = {'version': version, 'manifest_sha256': sha(raw), 'patches': patch_hashes}
    return {'manifest': manifest, 'binding': binding, 'source_hashes': expected,
            'changed_sources': changed, 'stage': ROOT / f'build/surface-diag-v{version}'}


def verify_record(record):
    config = configuration(record['version'])
    # Original v725 results predate this additional binding; their image and raw
    # evidence remain independently checked. New versions require the binding.
    if record['version'] >= 726 or 'diagnostic_binding' in record:
        assert record['diagnostic_binding'] == config['binding'], 'Diagnostic source binding differs'
    if record['version'] in (WLED_VERSION, LOG_VERSION, WLED_LANE_VERSION, WLED_STAGE2_VERSION, PERIPH_V740_VERSION):
        if record['version'] == PERIPH_V740_VERSION:
            assert record['kernel_sha256'] in (PERIPH_V740_KERNEL_SHA, PERIPH_V740_R2_KERNEL_SHA, PERIPH_V740_R3_KERNEL_SHA, PERIPH_V741_KERNEL_SHA, PERIPH_V742_KERNEL_SHA, PERIPH_V743_KERNEL_SHA, PERIPH_V743_R2_KERNEL_SHA, PERIPH_V743_R3_KERNEL_SHA, PERIPH_V744_KERNEL_SHA, PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA), 'WLED kernel identity differs'
        else:
            assert record['kernel_sha256'] == config['kernel_sha256'], 'WLED kernel identity differs'
        assert record['source_revision'] == config['binding']['manifest_sha256'], 'WLED source revision differs'
    return config


def kernel_path(version, kernel_sha=None):
    config = configuration(version)
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V740_R2_KERNEL_SHA:
        return ROOT / PERIPH_V740_R2_BUILD / 'kernel.v740-r2.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V740_R3_KERNEL_SHA:
        return ROOT / PERIPH_V740_R3_BUILD / 'kernel.v740-r3.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V741_KERNEL_SHA:
        return ROOT / PERIPH_V741_BUILD / 'kernel.v741.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V742_KERNEL_SHA:
        return ROOT / PERIPH_V742_BUILD / 'kernel.v742.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V743_KERNEL_SHA:
        return ROOT / PERIPH_V743_BUILD / 'kernel.v743.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V743_R2_KERNEL_SHA:
        return ROOT / PERIPH_V743_R2_BUILD / 'kernel.v743-r2.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V743_R3_KERNEL_SHA:
        return ROOT / PERIPH_V743_R3_BUILD / 'kernel.v743-r3.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V744_KERNEL_SHA:
        return ROOT / PERIPH_V744_BUILD / 'kernel.v744.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V745_KERNEL_SHA:
        return ROOT / PERIPH_V745_BUILD / 'kernel.v745.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V745_R2_KERNEL_SHA:
        return ROOT / PERIPH_V745_R2_BUILD / 'kernel.v745-r2.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V746_KERNEL_SHA:
        return ROOT / PERIPH_V746_BUILD / 'kernel.v746.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V747_KERNEL_SHA:
        return ROOT / PERIPH_V747_BUILD / 'kernel.v747.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V748_KERNEL_SHA:
        return ROOT / PERIPH_V748_BUILD / 'kernel.v748.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V749_KERNEL_SHA:
        return ROOT / PERIPH_V749_BUILD / 'kernel.v749.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V750_KERNEL_SHA:
        return ROOT / PERIPH_V750_BUILD / 'kernel.v750.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V751_KERNEL_SHA:
        return ROOT / PERIPH_V751_BUILD / 'kernel.v751.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V752_KERNEL_SHA:
        return ROOT / PERIPH_V752_BUILD / 'kernel.v752.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V753_KERNEL_SHA:
        return ROOT / PERIPH_V753_BUILD / 'kernel.v753.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V754_KERNEL_SHA:
        return ROOT / PERIPH_V754_BUILD / 'kernel.v754.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V755_KERNEL_SHA:
        return ROOT / PERIPH_V755_BUILD / 'kernel.v755.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V756_KERNEL_SHA:
        return ROOT / PERIPH_V756_BUILD / 'kernel.v756.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V757_KERNEL_SHA:
        return ROOT / PERIPH_V757_BUILD / 'kernel.v757.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V758_KERNEL_SHA:
        return ROOT / PERIPH_V758_BUILD / 'kernel.v758.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V759_KERNEL_SHA:
        return ROOT / PERIPH_V759_BUILD / 'kernel.v759.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V760_KERNEL_SHA:
        return ROOT / PERIPH_V760_BUILD / 'kernel.v760.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V761_KERNEL_SHA:
        return ROOT / PERIPH_V761_BUILD / 'kernel.v761.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V762_KERNEL_SHA:
        return ROOT / PERIPH_V762_BUILD / 'kernel.v762.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V763_KERNEL_SHA:
        return ROOT / PERIPH_V763_BUILD / 'kernel.v763.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V764_KERNEL_SHA:
        return ROOT / PERIPH_V764_BUILD / 'kernel.v764.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V765_KERNEL_SHA:
        return ROOT / PERIPH_V765_BUILD / 'kernel.v765.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V766_KERNEL_SHA:
        return ROOT / PERIPH_V766_BUILD / 'kernel.v766.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V767_KERNEL_SHA:
        return ROOT / PERIPH_V767_BUILD / 'kernel.v767.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V768_KERNEL_SHA:
        return ROOT / PERIPH_V768_BUILD / 'kernel.v768.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V769_KERNEL_SHA:
        return ROOT / PERIPH_V769_BUILD / 'kernel.v769.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V770_KERNEL_SHA:
        return ROOT / PERIPH_V770_BUILD / 'kernel.v770.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V770P1_KERNEL_SHA:
        return ROOT / PERIPH_V770P1_BUILD / 'kernel.v770p1.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V770P2_KERNEL_SHA:
        return ROOT / PERIPH_V770P2_BUILD / 'kernel.v770p2.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V770P3_KERNEL_SHA:
        return ROOT / PERIPH_V770P3_BUILD / 'kernel.v770p3.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V770P4_KERNEL_SHA:
        return ROOT / PERIPH_V770P4_BUILD / 'kernel.v770p4.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V770P5_KERNEL_SHA:
        return ROOT / PERIPH_V770P5_BUILD / 'kernel.v770p5.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V771_KERNEL_SHA:
        return ROOT / PERIPH_V771_BUILD / 'kernel.v771.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V772_KERNEL_SHA:
        return ROOT / PERIPH_V772_BUILD / 'kernel.v772.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V773_KERNEL_SHA:
        return ROOT / PERIPH_V773_BUILD / 'kernel.v773.macho'
    if version == PERIPH_V740_VERSION and kernel_sha == PERIPH_V774_KERNEL_SHA:
        return ROOT / PERIPH_V774_BUILD / 'kernel.v774.macho'
    name = ('kernel.v740.macho' if version == PERIPH_V740_VERSION else
            'kernel.wave2-stage2.macho' if version == WLED_STAGE2_VERSION else
            'kernel.wled-lane-observer.macho' if version == WLED_LANE_VERSION else
            'kernel.log-tickets.macho' if version == LOG_VERSION else
            'kernel.wled-observer.macho' if version == WLED_VERSION else
            f'kernel.v{version}.macho')
    return config['stage'] / name


def verify_wled_kernel(version, raw):
    if version == PERIPH_V740_VERSION:
        digest = sha(raw)
        assert digest in (PERIPH_V740_KERNEL_SHA, PERIPH_V740_R2_KERNEL_SHA, PERIPH_V740_R3_KERNEL_SHA, PERIPH_V741_KERNEL_SHA, PERIPH_V742_KERNEL_SHA, PERIPH_V743_KERNEL_SHA, PERIPH_V743_R2_KERNEL_SHA, PERIPH_V743_R3_KERNEL_SHA, PERIPH_V744_KERNEL_SHA, PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA) and WLED_MARKER in raw and WLED_LANE_MARKER in raw and WLED_STAGE2_MARKER in raw and PERIPH_V740_MARKER in raw, 'Expected the exact linked v740/v741/v742/v743/v743-r2/v743-r3/v744/v745/v745-r2/v746/v747/v748/v749/v750/v751/v752/v753/v754/v755/v756/v757/v758/v759/v760/v761/v762/v763/v764/v765/v766/v767/v768/v769/v770 peripheral candidate'
        if digest in (PERIPH_V741_KERNEL_SHA, PERIPH_V742_KERNEL_SHA, PERIPH_V743_KERNEL_SHA, PERIPH_V743_R2_KERNEL_SHA, PERIPH_V743_R3_KERNEL_SHA, PERIPH_V744_KERNEL_SHA, PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V741_F1_MARKER in raw and PERIPH_V741_F2_MARKER in raw, 'Expected v741 F1/F2 markers in kernel.v741/v742/v743.macho'
        if digest in (PERIPH_V742_KERNEL_SHA, PERIPH_V743_KERNEL_SHA, PERIPH_V743_R2_KERNEL_SHA, PERIPH_V743_R3_KERNEL_SHA, PERIPH_V744_KERNEL_SHA, PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V742_F1_MARKER in raw, 'Expected v742 F1 TSENS marker in kernel.v742/v743.macho'
        if digest in (PERIPH_V743_KERNEL_SHA, PERIPH_V743_R2_KERNEL_SHA, PERIPH_V743_R3_KERNEL_SHA, PERIPH_V744_KERNEL_SHA, PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V743_F1_MARKER in raw, 'Expected v743 F1 CPUFREQ marker in kernel.v743/v743-r2/v743-r3.macho'
        if digest in (PERIPH_V744_KERNEL_SHA, PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V744_F1_MARKER in raw, 'Expected v744 F1 PWRTELE marker in kernel.v744/v745.macho'
        if digest in (PERIPH_V745_KERNEL_SHA, PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V745_F1_MARKER in raw, 'Expected v745 F1 PMICRTC marker in kernel.v745/v745-r2.macho'
        if digest in (PERIPH_V745_R2_KERNEL_SHA, PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V745_R2_DIAG_MARKER in raw, 'Expected v745-r2 PMICRTC diagnostic marker in kernel.v745-r2/v746.macho'
        if digest in (PERIPH_V746_KERNEL_SHA, PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V746_F1_MARKER in raw, 'Expected v746 F1 VREG marker in kernel.v746.macho'
        if digest in (PERIPH_V747_KERNEL_SHA, PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V747_F1_MARKER in raw, 'Expected v747 F1 PMICGPIO marker in kernel.v747.macho'
        if digest in (PERIPH_V748_KERNEL_SHA, PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V748_F1_MARKER in raw, 'Expected v748 F1 VADC marker in kernel.v748.macho'
        if digest in (PERIPH_V749_KERNEL_SHA, PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V749_F1_MARKER in raw, 'Expected v749 F1 TEMPALARM marker in kernel.v749.macho'
        if digest in (PERIPH_V750_KERNEL_SHA, PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V750_F1_MARKER in raw, 'Expected v750 F1 COINCELL marker in kernel.v750.macho'
        if digest in (PERIPH_V751_KERNEL_SHA, PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V751_F1_MARKER in raw, 'Expected v751 F1 REVID marker in kernel.v751.macho'
        if digest in (PERIPH_V752_KERNEL_SHA, PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V752_F1_MARKER in raw, 'Expected v752 F1 BCL marker in kernel.v752.macho'
        if digest in (PERIPH_V753_KERNEL_SHA, PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V753_F1_MARKER in raw, 'Expected v753 F1 TYPEC marker in kernel.v753.macho'
        if digest in (PERIPH_V754_KERNEL_SHA, PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V754_F1_MARKER in raw, 'Expected v754 F1 FLASH marker in kernel.v754.macho'
        if digest in (PERIPH_V755_KERNEL_SHA, PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V755_F1_MARKER in raw, 'Expected v755 F1 BATIF marker in kernel.v755.macho'
        if digest in (PERIPH_V756_KERNEL_SHA, PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V756_F1_MARKER in raw, 'Expected v756 F1 DCIN marker in kernel.v756.macho'
        if digest in (PERIPH_V757_KERNEL_SHA, PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V757_F1_MARKER in raw, 'Expected v757 F1 CHGR marker in kernel.v757.macho'
        if digest in (PERIPH_V758_KERNEL_SHA, PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V758_F1_MARKER in raw, 'Expected v758 F1 RRADC marker in kernel.v758.macho'
        if digest in (PERIPH_V759_KERNEL_SHA, PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V759_F1_MARKER in raw, 'Expected v759 F1 PON marker in kernel.v759.macho'
        if digest in (PERIPH_V760_KERNEL_SHA, PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V760_F1_MARKER in raw, 'Expected v760 F1 PDPHY marker in kernel.v760.macho'
        if digest in (PERIPH_V761_KERNEL_SHA, PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V761_F1_MARKER in raw, 'Expected v761 F1 WLED marker in kernel.v761.macho'
        if digest in (PERIPH_V762_KERNEL_SHA, PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V762_F1_MARKER in raw, 'Expected v762 F1 LPG marker in kernel.v762.macho'
        if digest in (PERIPH_V763_KERNEL_SHA, PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V763_F1_MARKER in raw, 'Expected v763 F1 QNOVO marker in kernel.v763.macho'
        if digest in (PERIPH_V764_KERNEL_SHA, PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V764_F1_MARKER in raw, 'Expected v764 F1 MISC marker in kernel.v764.macho'
        if digest in (PERIPH_V765_KERNEL_SHA, PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V765_F1_MARKER in raw, 'Expected v765 F1 PMIPON marker in kernel.v765.macho'
        if digest in (PERIPH_V766_KERNEL_SHA, PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V766_F1_MARKER in raw, 'Expected v766 F1 SMBMISC marker in kernel.v766.macho'
        if digest in (PERIPH_V767_KERNEL_SHA, PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V767_F1_MARKER in raw, 'Expected v767 F1 OTG marker in kernel.v767.macho'
        if digest in (PERIPH_V768_KERNEL_SHA, PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V768_F1_MARKER in raw, 'Expected v768 F1 PM8005GPIO marker in kernel.v768.macho'
        if digest in (PERIPH_V769_KERNEL_SHA, PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V769_F1_MARKER in raw, 'Expected v769 F1 ADCTM marker in kernel.v769.macho'
        if digest in (PERIPH_V770_KERNEL_SHA, PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA, PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V770_F1_MARKER in raw, 'Expected v770 F1 LPGLUT marker in kernel.v770.macho'
        if digest in (PERIPH_V770P1_KERNEL_SHA, PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA):
            assert PERIPH_V770P1_PANIC_MARKER in raw, 'Expected v770p1 SWEET_PANIC_WAIT marker in kernel.v770p1.macho'
        if digest in (PERIPH_V770P2_KERNEL_SHA, PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA):
            assert PERIPH_V770P2_EARLY_CDC_MARKER in raw and PERIPH_V770P2_PSCI_HALT_MARKER in raw, 'Expected v770p2/v770p3 SWEET_EARLY_CDC and SWEET_PSCI_HALT markers'
        if digest in (PERIPH_V770P3_KERNEL_SHA, PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA):
            assert PERIPH_V770P3_STAGE_MARKER in raw, 'Expected v770p3/v770p4 SWEET_BOOT_STAGE: pre_iokit marker'
        if digest in (PERIPH_V770P4_KERNEL_SHA, PERIPH_V770P5_KERNEL_SHA):
            assert PERIPH_V770P4_FB_MARKER in raw, 'Expected v770p4/v770p5 sweetfbdiag marker'
        if digest == PERIPH_V770P5_KERNEL_SHA:
            assert PERIPH_V770P5_SYNC_MARKER in raw, 'Expected v770p5 pre_wdt_map marker'
        if digest in (PERIPH_V771_KERNEL_SHA, PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V771_F1_MARKER in raw, 'Expected v771 F1 FGMEMIF marker in kernel.v771.macho'
        if digest in (PERIPH_V772_KERNEL_SHA, PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V772_F1_MARKER in raw, 'Expected v772 F1 FGBATTSOC marker in kernel.v772.macho'
        if digest in (PERIPH_V773_KERNEL_SHA, PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V773_F1_MARKER in raw, 'Expected v773 F1 FGBATTINFO marker in kernel.v773.macho'
        if digest in (PERIPH_V774_KERNEL_SHA, PERIPH_V775_KERNEL_SHA):
            assert PERIPH_V774_F1_MARKER in raw, 'Expected v774 F1 PM8005S1 marker in kernel.v774.macho'
        if digest == PERIPH_V775_KERNEL_SHA:
            assert PERIPH_V775_F1_MARKER in raw, 'Expected v775 F1 PM8005TA marker in kernel.v775.macho'
    elif version == WLED_STAGE2_VERSION:
        assert sha(raw) == WLED_STAGE2_KERNEL_SHA and WLED_MARKER in raw and WLED_LANE_MARKER in raw and WLED_STAGE2_MARKER in raw and PERIPH_V740_MARKER not in raw, 'Expected the exact linked WLED Stage 2 candidate'
    elif version == WLED_LANE_VERSION:
        assert sha(raw) == WLED_LANE_KERNEL_SHA and WLED_MARKER in raw and WLED_LANE_MARKER in raw and WLED_STAGE2_MARKER not in raw and PERIPH_V740_MARKER not in raw, 'Expected the exact linked WLED lane candidate'
    elif version == LOG_VERSION:
        assert sha(raw)==LOG_KERNEL_SHA and WLED_MARKER in raw,'Expected the exact linked console candidate'
        assert WLED_LANE_MARKER not in raw and WLED_STAGE2_MARKER not in raw and PERIPH_V740_MARKER not in raw, 'WLED lane/stage2 marker requires v733/v734'
    elif version == WLED_VERSION:
        assert sha(raw) == WLED_KERNEL_SHA and WLED_MARKER in raw, 'Expected the exact linked WLED candidate'
        assert WLED_LANE_MARKER not in raw and WLED_STAGE2_MARKER not in raw and PERIPH_V740_MARKER not in raw, 'WLED lane/stage2 marker requires v733/v734'
    elif WLED_MARKER in raw:
        raise ValueError('The WLED candidate requires its own diagnostic version')
    elif WLED_LANE_MARKER in raw or WLED_STAGE2_MARKER in raw or PERIPH_V740_MARKER in raw:
        raise ValueError('The WLED lane/stage2 candidate requires its own diagnostic version')


def audit(version, kernel_sha=None):
    config = configuration(version)
    if version == PERIPH_V740_VERSION:
        base = audit(WLED_STAGE2_VERSION, WLED_STAGE2_KERNEL_SHA)
        if kernel_sha == PERIPH_V740_R2_KERNEL_SHA:
            r2_stage = ROOT / PERIPH_V740_R2_BUILD
            bm = json.loads((r2_stage / 'v740-r2-build-manifest.json').read_bytes())
            am = json.loads((r2_stage / 'v740-r2-macho-audit.json').read_bytes())
            assert bm['version'] == '740-r2' or am['verdict'] == 'PASS'
            assert am['verdict'] == 'PASS' and am['passed_count'] == 13 and am['failed_count'] == 0
            assert sha((r2_stage / 'kernel.v740-r2.macho').read_bytes()) == PERIPH_V740_R2_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V740_R2_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V740_R3_KERNEL_SHA:
            r3_stage = ROOT / PERIPH_V740_R3_BUILD
            bm = json.loads((r3_stage / 'v740-r3-build-manifest.json').read_bytes())
            assert bm['version'] == '740-r3'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((r3_stage / 'kernel.v740-r3.macho').read_bytes()) == PERIPH_V740_R3_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V740_R3_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V741_KERNEL_SHA:
            v741_stage = ROOT / PERIPH_V741_BUILD
            bm = json.loads((v741_stage / 'v741-build-manifest.json').read_bytes())
            assert bm['version'] == '741'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v741_stage / 'kernel.v741.macho').read_bytes()) == PERIPH_V741_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V741_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V742_KERNEL_SHA:
            v742_stage = ROOT / PERIPH_V742_BUILD
            bm = json.loads((v742_stage / 'v742-build-manifest.json').read_bytes())
            assert bm['version'] == '742'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v742_stage / 'kernel.v742.macho').read_bytes()) == PERIPH_V742_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V742_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V743_KERNEL_SHA:
            v743_stage = ROOT / PERIPH_V743_BUILD
            bm = json.loads((v743_stage / 'v743-build-manifest.json').read_bytes())
            assert bm['version'] == '743'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v743_stage / 'kernel.v743.macho').read_bytes()) == PERIPH_V743_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V743_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V743_R2_KERNEL_SHA:
            v743_r2_stage = ROOT / PERIPH_V743_R2_BUILD
            bm = json.loads((v743_r2_stage / 'v743-r2-build-manifest.json').read_bytes())
            assert bm['version'] == '743-r2'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v743_r2_stage / 'kernel.v743-r2.macho').read_bytes()) == PERIPH_V743_R2_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V743_R2_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r2_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V743_R3_KERNEL_SHA:
            v743_r3_stage = ROOT / PERIPH_V743_R3_BUILD
            bm = json.loads((v743_r3_stage / 'v743-r3-build-manifest.json').read_bytes())
            assert bm['version'] == '743-r3'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v743_r3_stage / 'kernel.v743-r3.macho').read_bytes()) == PERIPH_V743_R3_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V743_R3_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V744_KERNEL_SHA:
            v744_stage = ROOT / PERIPH_V744_BUILD
            bm = json.loads((v744_stage / 'v744-build-manifest.json').read_bytes())
            assert bm['version'] == '744'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v744_stage / 'kernel.v744.macho').read_bytes()) == PERIPH_V744_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V744_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V745_KERNEL_SHA:
            v745_stage = ROOT / PERIPH_V745_BUILD
            bm = json.loads((v745_stage / 'v745-build-manifest.json').read_bytes())
            assert bm['version'] == '745'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v745_stage / 'kernel.v745.macho').read_bytes()) == PERIPH_V745_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V745_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V745_R2_KERNEL_SHA:
            v745_r2_stage = ROOT / PERIPH_V745_R2_BUILD
            bm = json.loads((v745_r2_stage / 'v745-r2-build-manifest.json').read_bytes())
            assert bm['version'] == '745-r2'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v745_r2_stage / 'kernel.v745-r2.macho').read_bytes()) == PERIPH_V745_R2_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V745_R2_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V746_KERNEL_SHA:
            v746_stage = ROOT / PERIPH_V746_BUILD
            bm = json.loads((v746_stage / 'v746-build-manifest.json').read_bytes())
            assert bm['version'] in ('746', '745-r2')
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v746_stage / 'kernel.v746.macho').read_bytes()) == PERIPH_V746_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V746_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V747_KERNEL_SHA:
            v747_stage = ROOT / PERIPH_V747_BUILD
            bm = json.loads((v747_stage / 'v747-build-manifest.json').read_bytes())
            assert bm['version'] == '747'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v747_stage / 'kernel.v747.macho').read_bytes()) == PERIPH_V747_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V747_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V748_KERNEL_SHA:
            v748_stage = ROOT / PERIPH_V748_BUILD
            bm = json.loads((v748_stage / 'v748-build-manifest.json').read_bytes())
            assert bm['version'] == '748'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v748_stage / 'kernel.v748.macho').read_bytes()) == PERIPH_V748_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V748_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V749_KERNEL_SHA:
            v749_stage = ROOT / PERIPH_V749_BUILD
            bm = json.loads((v749_stage / 'v749-build-manifest.json').read_bytes())
            assert bm['version'] == '749'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v749_stage / 'kernel.v749.macho').read_bytes()) == PERIPH_V749_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V749_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V750_KERNEL_SHA:
            v750_stage = ROOT / PERIPH_V750_BUILD
            bm = json.loads((v750_stage / 'v750-build-manifest.json').read_bytes())
            assert bm['version'] == '750'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v750_stage / 'kernel.v750.macho').read_bytes()) == PERIPH_V750_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V750_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V751_KERNEL_SHA:
            v751_stage = ROOT / PERIPH_V751_BUILD
            bm = json.loads((v751_stage / 'v751-build-manifest.json').read_bytes())
            assert bm['version'] == '751'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v751_stage / 'kernel.v751.macho').read_bytes()) == PERIPH_V751_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V751_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V752_KERNEL_SHA:
            v752_stage = ROOT / PERIPH_V752_BUILD
            bm = json.loads((v752_stage / 'v752-build-manifest.json').read_bytes())
            assert bm['version'] == '752'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v752_stage / 'kernel.v752.macho').read_bytes()) == PERIPH_V752_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V752_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V753_KERNEL_SHA:
            v753_stage = ROOT / PERIPH_V753_BUILD
            bm = json.loads((v753_stage / 'v753-build-manifest.json').read_bytes())
            assert bm['version'] == '753'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v753_stage / 'kernel.v753.macho').read_bytes()) == PERIPH_V753_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V753_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V754_KERNEL_SHA:
            v754_stage = ROOT / PERIPH_V754_BUILD
            bm = json.loads((v754_stage / 'v754-build-manifest.json').read_bytes())
            assert bm['version'] == '754'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v754_stage / 'kernel.v754.macho').read_bytes()) == PERIPH_V754_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V754_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V755_KERNEL_SHA:
            v755_stage = ROOT / PERIPH_V755_BUILD
            bm = json.loads((v755_stage / 'v755-build-manifest.json').read_bytes())
            assert bm['version'] == '755'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v755_stage / 'kernel.v755.macho').read_bytes()) == PERIPH_V755_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V755_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V756_KERNEL_SHA:
            v756_stage = ROOT / PERIPH_V756_BUILD
            bm = json.loads((v756_stage / 'v756-build-manifest.json').read_bytes())
            assert bm['version'] == '756'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v756_stage / 'kernel.v756.macho').read_bytes()) == PERIPH_V756_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V756_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V757_KERNEL_SHA:
            v757_stage = ROOT / PERIPH_V757_BUILD
            bm = json.loads((v757_stage / 'v757-build-manifest.json').read_bytes())
            assert bm['version'] == '757'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v757_stage / 'kernel.v757.macho').read_bytes()) == PERIPH_V757_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V757_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V758_KERNEL_SHA:
            v758_stage = ROOT / PERIPH_V758_BUILD
            bm = json.loads((v758_stage / 'v758-build-manifest.json').read_bytes())
            assert bm['version'] == '758'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v758_stage / 'kernel.v758.macho').read_bytes()) == PERIPH_V758_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V758_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V759_KERNEL_SHA:
            v759_stage = ROOT / PERIPH_V759_BUILD
            bm = json.loads((v759_stage / 'v759-build-manifest.json').read_bytes())
            assert bm['version'] == '759'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v759_stage / 'kernel.v759.macho').read_bytes()) == PERIPH_V759_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V759_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V760_KERNEL_SHA:
            v760_stage = ROOT / PERIPH_V760_BUILD
            bm = json.loads((v760_stage / 'v760-build-manifest.json').read_bytes())
            assert bm['version'] == '760'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v760_stage / 'kernel.v760.macho').read_bytes()) == PERIPH_V760_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V760_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V761_KERNEL_SHA:
            v761_stage = ROOT / PERIPH_V761_BUILD
            bm = json.loads((v761_stage / 'v761-build-manifest.json').read_bytes())
            assert bm['version'] == '761'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v761_stage / 'kernel.v761.macho').read_bytes()) == PERIPH_V761_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V761_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V762_KERNEL_SHA:
            v762_stage = ROOT / PERIPH_V762_BUILD
            bm = json.loads((v762_stage / 'v762-build-manifest.json').read_bytes())
            assert bm['version'] == '762'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v762_stage / 'kernel.v762.macho').read_bytes()) == PERIPH_V762_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V762_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V763_KERNEL_SHA:
            v763_stage = ROOT / PERIPH_V763_BUILD
            bm = json.loads((v763_stage / 'v763-build-manifest.json').read_bytes())
            assert bm['version'] == '763'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v763_stage / 'kernel.v763.macho').read_bytes()) == PERIPH_V763_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V763_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V764_KERNEL_SHA:
            v764_stage = ROOT / PERIPH_V764_BUILD
            bm = json.loads((v764_stage / 'v764-build-manifest.json').read_bytes())
            assert bm['version'] == '764'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v764_stage / 'kernel.v764.macho').read_bytes()) == PERIPH_V764_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V764_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V765_KERNEL_SHA:
            v765_stage = ROOT / PERIPH_V765_BUILD
            bm = json.loads((v765_stage / 'v765-build-manifest.json').read_bytes())
            assert bm['version'] == '765'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v765_stage / 'kernel.v765.macho').read_bytes()) == PERIPH_V765_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V765_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'v765_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V766_KERNEL_SHA:
            v766_stage = ROOT / PERIPH_V766_BUILD
            bm = json.loads((v766_stage / 'v766-build-manifest.json').read_bytes())
            assert bm['version'] == '766'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v766_stage / 'kernel.v766.macho').read_bytes()) == PERIPH_V766_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V766_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'v765_periph_candidate_verified': True, 'v766_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V767_KERNEL_SHA:
            v767_stage = ROOT / PERIPH_V767_BUILD
            bm = json.loads((v767_stage / 'v767-build-manifest.json').read_bytes())
            assert bm['version'] == '767'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v767_stage / 'kernel.v767.macho').read_bytes()) == PERIPH_V767_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V767_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'v765_periph_candidate_verified': True, 'v766_periph_candidate_verified': True, 'v767_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V768_KERNEL_SHA:
            v768_stage = ROOT / PERIPH_V768_BUILD
            bm = json.loads((v768_stage / 'v768-build-manifest.json').read_bytes())
            assert bm['version'] == '768'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v768_stage / 'kernel.v768.macho').read_bytes()) == PERIPH_V768_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V768_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'v765_periph_candidate_verified': True, 'v766_periph_candidate_verified': True, 'v767_periph_candidate_verified': True, 'v768_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V769_KERNEL_SHA:
            v769_stage = ROOT / PERIPH_V769_BUILD
            bm = json.loads((v769_stage / 'v769-build-manifest.json').read_bytes())
            assert bm['version'] == '769'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v769_stage / 'kernel.v769.macho').read_bytes()) == PERIPH_V769_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V769_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'v765_periph_candidate_verified': True, 'v766_periph_candidate_verified': True, 'v767_periph_candidate_verified': True, 'v768_periph_candidate_verified': True, 'v769_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V770_KERNEL_SHA:
            v770_stage = ROOT / PERIPH_V770_BUILD
            bm = json.loads((v770_stage / 'v770-build-manifest.json').read_bytes())
            assert bm['version'] == '770'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v770_stage / 'kernel.v770.macho').read_bytes()) == PERIPH_V770_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V770_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'v765_periph_candidate_verified': True, 'v766_periph_candidate_verified': True, 'v767_periph_candidate_verified': True, 'v768_periph_candidate_verified': True, 'v769_periph_candidate_verified': True, 'v770_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V771_KERNEL_SHA:
            v771_stage = ROOT / PERIPH_V771_BUILD
            bm = json.loads((v771_stage / 'v771-build-manifest.json').read_bytes())
            assert bm['version'] == '771'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v771_stage / 'kernel.v771.macho').read_bytes()) == PERIPH_V771_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V771_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'v765_periph_candidate_verified': True, 'v766_periph_candidate_verified': True, 'v767_periph_candidate_verified': True, 'v768_periph_candidate_verified': True, 'v769_periph_candidate_verified': True, 'v770_periph_candidate_verified': True, 'v771_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V772_KERNEL_SHA:
            v772_stage = ROOT / PERIPH_V772_BUILD
            bm = json.loads((v772_stage / 'v772-build-manifest.json').read_bytes())
            assert bm['version'] == '772'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v772_stage / 'kernel.v772.macho').read_bytes()) == PERIPH_V772_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V772_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v740_periph_candidate_verified': True, 'v741_periph_candidate_verified': True,
                    'v742_periph_candidate_verified': True, 'v743_periph_candidate_verified': True,
                    'v743_r3_periph_candidate_verified': True, 'v744_periph_candidate_verified': True,
                    'v745_periph_candidate_verified': True, 'v745_r2_periph_candidate_verified': True,
                    'v746_periph_candidate_verified': True, 'v747_periph_candidate_verified': True, 'v748_periph_candidate_verified': True, 'v749_periph_candidate_verified': True, 'v750_periph_candidate_verified': True, 'v751_periph_candidate_verified': True, 'v752_periph_candidate_verified': True, 'v753_periph_candidate_verified': True, 'v754_periph_candidate_verified': True, 'v755_periph_candidate_verified': True, 'v756_periph_candidate_verified': True, 'v757_periph_candidate_verified': True, 'v758_periph_candidate_verified': True, 'v759_periph_candidate_verified': True, 'v760_periph_candidate_verified': True, 'v761_periph_candidate_verified': True, 'v762_periph_candidate_verified': True, 'v763_periph_candidate_verified': True, 'v764_periph_candidate_verified': True, 'v765_periph_candidate_verified': True, 'v766_periph_candidate_verified': True, 'v767_periph_candidate_verified': True, 'v768_periph_candidate_verified': True, 'v769_periph_candidate_verified': True, 'v770_periph_candidate_verified': True, 'v771_periph_candidate_verified': True, 'v772_periph_candidate_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V770P1_KERNEL_SHA:
            v770p1_stage = ROOT / PERIPH_V770P1_BUILD
            bm = json.loads((v770p1_stage / 'v770p1-build-manifest.json').read_bytes())
            assert bm['version'] == '770p1'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v770p1_stage / 'kernel.v770p1.macho').read_bytes()) == PERIPH_V770P1_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V770P1_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v770p1_panic_cdc_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V770P3_KERNEL_SHA:
            v770p3_stage = ROOT / PERIPH_V770P3_BUILD
            bm = json.loads((v770p3_stage / 'v770p3-build-manifest.json').read_bytes())
            assert bm['version'] == '770p3'
            assert bm['undef_count'] == 0
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert sha((v770p3_stage / 'kernel.v770p3.macho').read_bytes()) == PERIPH_V770P3_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V770P3_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v770p3_early_cdc_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V770P4_KERNEL_SHA:
            v770p4_stage = ROOT / PERIPH_V770P4_BUILD
            bm = json.loads((v770p4_stage / 'v770p4-build-manifest.json').read_bytes())
            assert bm['version'] == '770p4'
            assert bm['undef_count'] == 0
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert sha((v770p4_stage / 'kernel.v770p4.macho').read_bytes()) == PERIPH_V770P4_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V770P4_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v770p4_fb_band_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V770P5_KERNEL_SHA:
            v770p5_stage = ROOT / PERIPH_V770P5_BUILD
            bm = json.loads((v770p5_stage / 'v770p5-build-manifest.json').read_bytes())
            assert bm['version'] == '770p5' and bm['undef_count'] == 0 and all(bm['markers'].values())
            assert sha((v770p5_stage / 'kernel.v770p5.macho').read_bytes()) == PERIPH_V770P5_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V770P5_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v770p5_sync_cdc_verified': True, 'base_frozen_source_audit': base}
        if kernel_sha == PERIPH_V770P2_KERNEL_SHA:
            v770p2_stage = ROOT / PERIPH_V770P2_BUILD
            bm = json.loads((v770p2_stage / 'v770p2-build-manifest.json').read_bytes())
            assert bm['version'] == '770p2'
            assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
            assert all(v['bytes_changed'] == 0 for v in bm['frozen_sources'].values())
            assert len(bm['frozen_objects']) == 1107 and all(v['pre_sha256'] == v['post_sha256'] for v in bm['frozen_objects'].values())
            assert sha((v770p2_stage / 'kernel.v770p2.macho').read_bytes()) == PERIPH_V770P2_KERNEL_SHA
            verify_wled_kernel(version, kernel_path(version, kernel_sha).read_bytes())
            return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                    'actual_sources_match': True, 'kernel_sha256': PERIPH_V770P2_KERNEL_SHA, 'diagnostic_markers_linked': True,
                    'v770p2_panic_cdc_verified': True, 'base_frozen_source_audit': base}
        stage = config['stage']
        m = config['manifest']
        bm_raw = (stage / 'v740-build-manifest.json').read_bytes()
        am_raw = (stage / 'v740-macho-audit.json').read_bytes()
        assert sha(bm_raw) == m['artifacts']['v740-build-manifest.json']['sha256']
        assert sha(am_raw) == m['artifacts']['v740-macho-audit.json']['sha256']
        bm = json.loads(bm_raw)
        am = json.loads(am_raw)
        assert bm['version'] == PERIPH_V740_VERSION and bm['base_version'] == WLED_STAGE2_VERSION
        assert bm['kernel']['sha256'] == PERIPH_V740_KERNEL_SHA and bm['kernel']['bytes'] == 20761872
        assert am['verdict'] == 'PASS' and am['passed_count'] == 13 and am['failed_count'] == 0
        assert bm['frozen_sources']['SweetGPU.cpp']['post_sha256'] == 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157'
        assert bm['frozen_sources']['SweetGPU.cpp']['bytes_changed'] == 0
        assert bm['frozen_sources']['xnu/lilac-current.patch']['bytes_changed'] == 0
        for obj in bm['compiled_objects']:
            assert sha((stage / obj['name']).read_bytes()) == obj['sha256'], obj['name']
        verify_wled_kernel(version, kernel_path(version).read_bytes())
        assert kernel_sha is None or kernel_sha == PERIPH_V740_KERNEL_SHA
        return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                'actual_sources_match': True, 'kernel_sha256': PERIPH_V740_KERNEL_SHA, 'diagnostic_markers_linked': True,
                'v740_periph_candidate_verified': True, 'base_frozen_source_audit': base}
    if version == WLED_STAGE2_VERSION:
        base = audit(LOG_VERSION, LOG_KERNEL_SHA)
        stage = config['stage']
        m = config['manifest']
        link_raw = (stage / 'manifest.json').read_bytes()
        assert sha(link_raw) == m['link_manifest_sha256']
        link = json.loads(link_raw)
        assert link['baseline_exact_except_UUID'] and link['frozen_sources_and_objects_preserved'] and link['wled_stage2_conservative_dimming']
        assert link['verified_ceiling'] == 2048 and link['min_duty'] == 16
        assert link['candidate_kernel_sha256'] == WLED_STAGE2_KERNEL_SHA
        assert link['new_spmi_object_sha256'] == m['new_spmi_object_sha256']
        assert link['new_fb_object_sha256'] == m['new_fb_object_sha256']
        assert link['new_backlight_object_sha256'] == m['new_backlight_object_sha256']
        assert link['new_battery_object_sha256'] == m['new_battery_object_sha256']
        assert link['new_usb_debug_object_sha256'] == m['new_usb_debug_object_sha256']
        assert link['new_touch_rmi4_object_sha256'] == m['new_touch_rmi4_object_sha256']
        assert link['new_keys_object_sha256'] == m['new_keys_object_sha256']
        assert link['new_platform_expert_object_sha256'] == m['new_platform_expert_object_sha256']
        assert sha((stage / 'sweet_spmi.arm64.o').read_bytes()) == m['new_spmi_object_sha256']
        assert sha((stage / 'SweetFramebuffer.arm64.cpo').read_bytes()) == m['new_fb_object_sha256']
        assert sha((stage / 'AppleARMBacklight.arm64.cpo').read_bytes()) == m['new_backlight_object_sha256']
        assert sha((stage / 'SweetBattery.arm64.cpo').read_bytes()) == m['new_battery_object_sha256']
        assert sha((stage / 'vermeer_usb_debug.arm64.o').read_bytes()) == m['new_usb_debug_object_sha256']
        assert sha((stage / 'sweet_touch_rmi4.arm64.o').read_bytes()) == m['new_touch_rmi4_object_sha256']
        assert sha((stage / 'sweet_keys.arm64.o').read_bytes()) == m['new_keys_object_sha256']
        assert sha((stage / 'SweetPlatformExpert.arm64.cpo').read_bytes()) == m['new_platform_expert_object_sha256']
        for p, h in m['source_overrides'].items():
            assert sha((stage / 'overlay' / p).read_bytes()) == h, p
        verify_wled_kernel(version, kernel_path(version).read_bytes())
        assert kernel_sha is None or kernel_sha == WLED_STAGE2_KERNEL_SHA
        return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                'actual_sources_match': True, 'kernel_sha256': WLED_STAGE2_KERNEL_SHA, 'diagnostic_markers_linked': True,
                'wled_stage2_conservative_dimming': True, 'base_frozen_source_audit': base}
    if version == WLED_LANE_VERSION:
        base = audit(LOG_VERSION, LOG_KERNEL_SHA)
        stage = config['stage']
        m = config['manifest']
        link_raw = (stage / 'manifest.json').read_bytes()
        assert sha(link_raw) == m['link_manifest_sha256']
        link = json.loads(link_raw)
        assert link['baseline_exact_except_UUID'] and link['frozen_sources_and_objects_preserved'] and link['read_only_wled_lane_observer']
        assert link['candidate_kernel_sha256'] == WLED_LANE_KERNEL_SHA
        assert link['new_spmi_object_sha256'] == m['new_spmi_object_sha256']
        assert link['new_fb_object_sha256'] == m['new_fb_object_sha256']
        assert sha((stage / 'sweet_spmi.arm64.o').read_bytes()) == m['new_spmi_object_sha256']
        assert sha((stage / 'SweetFramebuffer.arm64.cpo').read_bytes()) == m['new_fb_object_sha256']
        for p, h in m['source_overrides'].items():
            assert sha((stage / 'overlay' / p).read_bytes()) == h, p
        verify_wled_kernel(version, kernel_path(version).read_bytes())
        assert kernel_sha is None or kernel_sha == WLED_LANE_KERNEL_SHA
        return {'version': version, 'audited_sources': len(config['source_hashes']), 'source_binding': config['binding'],
                'actual_sources_match': True, 'kernel_sha256': WLED_LANE_KERNEL_SHA, 'diagnostic_markers_linked': True,
                'read_only_wled_lane_observer': True, 'base_frozen_source_audit': base}
    if version==LOG_VERSION:
        base=audit(WLED_VERSION,WLED_KERNEL_SHA);root=ROOT/'build/log-tickets-r1-20261127';m=config['manifest']
        link_raw=(root/'link/manifest.json').read_bytes();overlay_raw=(root/'overlay/manifest.json').read_bytes()
        assert sha(link_raw)==m['link_manifest_sha256'] and sha(overlay_raw)==m['overlay_manifest_sha256']
        link=json.loads(link_raw);overlay=json.loads(overlay_raw)
        assert link['baseline_exact_except_UUID'] and link['frozen_sources_and_objects_preserved'] and link['logging_only']
        assert link['candidate_kernel_sha256']==LOG_KERNEL_SHA and link['new_logger_object_sha256']==m['logger_object_sha256']
        assert link['only_replaced_object'].endswith('/bsd/DEVELOPMENT/vermeer_debug.o')
        assert sha((root/'logger.arm64.o').read_bytes())==m['logger_object_sha256']
        assert overlay['overlay_sources']==m['source_overrides'] and overlay['RPC_callback_tail_exact_byte_equal']
        for p,h in m['source_overrides'].items():assert sha((root/'overlay/overlay'/p).read_bytes())==h,p
        for p,h in link['original_link_inputs_sha256'].items():assert sha(Path(p).read_bytes())==h,p
        verify_wled_kernel(version,kernel_path(version).read_bytes())
        assert kernel_sha is None or kernel_sha==LOG_KERNEL_SHA
        return {'version':version,'audited_sources':len(config['source_hashes']),'source_binding':config['binding'],
                'actual_sources_match':True,'kernel_sha256':LOG_KERNEL_SHA,'diagnostic_markers_linked':True,
                'logger_only_object_replacement_checked':True,'base_frozen_source_audit':base}
    if version == WLED_VERSION:
        audit(730, config['manifest']['base_kernel_sha256'])
        stage = config['stage']
        receipt = (stage / 'link-proof.json').read_bytes()
        assert sha(receipt) == WLED_LINK_PROOF_SHA
        proof = json.loads(receipt)
        assert proof['overlay_sources_sha256'] == WLED_SOURCES
        assert proof['candidate_kernel_sha256'] == WLED_KERNEL_SHA
        assert sha((stage / 'SweetFramebuffer.cpo').read_bytes()) == proof['candidate_framebuffer_object_sha256']
        assert sha((stage / 'SweetFramebuffer.cpp').read_bytes()) == config['source_hashes']['iokit/Kernel/arm/SweetFramebuffer.cpp']
        assert all(sha((stage / Path(path).name).read_bytes()) == digest for path, digest in WLED_SOURCES.items())
        verify_wled_kernel(version, kernel_path(version).read_bytes())
        assert kernel_sha is None or kernel_sha == WLED_KERNEL_SHA, 'Compiled WLED kernel differs from trial'
        return {'version': version, 'audited_sources': len(config['source_hashes']),
                'source_binding': config['binding'], 'actual_sources_match': True,
                'kernel_sha256': WLED_KERNEL_SHA, 'diagnostic_markers_linked': True}
    tree = ROOT / 'build/dxb/xnu'
    for path, digest in config['source_hashes'].items():
        assert sha((tree / path).read_bytes()) == digest, path
    result = {'version': version, 'audited_sources': len(config['source_hashes']),
              'source_binding': config['binding'], 'actual_sources_match': True}
    if kernel_sha:
        kernel = config['stage'] / f'kernel.v{version}.macho'
        raw = kernel.read_bytes()
        assert sha(raw) == kernel_sha, 'Compiled kernel differs from trial'
        assert b'SWEET SURF CALLER DIAG phase=' in raw
        if version >= 726:
            assert b'SWEET SURF MEMREF ERROR address=' in raw and b'SWEET SURF MEMREF INIT length=' in raw
        if version>=727:assert b'SWEET SURF READONLY id=' in raw
        if version>=730:assert b'SWEET SCREEN BEGIN token=' in raw and b'SWEET SCREEN SCAN token=' in raw
        result['kernel_sha256'] = sha(raw)
        result['diagnostic_markers_linked'] = True
    return result
