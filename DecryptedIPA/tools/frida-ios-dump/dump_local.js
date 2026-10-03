// frida-ios-dump agent (local-copy variant)
//
// Difference from upstream dump.js: instead of writing a *.fid* file on the
// device and pulling it over SCP, this agent reads the still-encrypted byte
// range (LC_ENCRYPTION_INFO crypt_off/crypt_size) straight out of process
// memory and ships it to the host over Frida.
//
// The host (dump_local.py) then splices those bytes into the *locally*
// extracted .app and repackages it.  Nothing is written on the device.

var LC_ENCRYPTION_INFO = 0x21;
var LC_ENCRYPTION_INFO_64 = 0x2c;
var MH_MAGIC = 0xfeedface, MH_CIGAM = 0xcefaedfe;
var MH_MAGIC_64 = 0xfeedfacf, MH_CIGAM_64 = 0xcffaedfe;

// frida >= 17 dropped the global Memory.read* helpers; NativePointer methods remain.
function u32(addr) { return addr.readU32(); }

function enumerateAppModules() {
    // frida >= 17 removed the *Sync variants.
    var mods = Process.enumerateModulesSync ? Process.enumerateModulesSync()
                                            : Process.enumerateModules();
    var out = [];
    for (var i = 0; i < mods.length; i++) {
        if (mods[i].path.indexOf(".app") !== -1) out.push(mods[i]);
    }
    return out;
}

function readCryptInfo(mod) {
    var base = mod.base;
    var magic = u32(base);
    if (magic !== MH_MAGIC && magic !== MH_CIGAM &&
        magic !== MH_MAGIC_64 && magic !== MH_CIGAM_64) {
        return null;
    }
    var is64 = (magic === MH_MAGIC_64 || magic === MH_CIGAM_64);
    var off = is64 ? 32 : 28;
    var ncmds = u32(base.add(16));
    for (var i = 0; i < ncmds; i++) {
        var cmd = u32(base.add(off));
        var cmdsize = u32(base.add(off + 4));
        if (cmd === LC_ENCRYPTION_INFO || cmd === LC_ENCRYPTION_INFO_64) {
            return {
                cryptid: u32(base.add(off + 16)),
                crypt_off: u32(base.add(off + 8)),
                crypt_size: u32(base.add(off + 12))
            };
        }
        off += cmdsize;
    }
    return null;
}

function run() {
    var mods = enumerateAppModules();
    for (var i = 0; i < mods.length; i++) {
        var m = mods[i];
        var info = readCryptInfo(m);
        if (info === null) continue;
        var bytes = null;
        if (info.cryptid !== 0 && info.crypt_size > 0) {
            bytes = m.base.add(info.crypt_off).readByteArray(info.crypt_size);
        }
        send({
            name: m.name,
            path: m.path,
            cryptid: info.cryptid,
            crypt_off: info.crypt_off,
            crypt_size: info.crypt_size
        }, bytes);
    }
    send({ done: true });
    recv(run);
}

recv(run);
