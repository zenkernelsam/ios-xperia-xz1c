#!/usr/bin/env python3
"""Build isolated safe per-FBO 32-row aligned GMEM overlay (ram-r20-stage7).

Never modifies deps/mesa, build/mesa-ios, build/mesa-ir3-cache-r1,
build/nir-callee-ssa-ios-r1-20261128, gpu/sweetgl/*, or prior ramdisks.
Keeps FD_MESA_DEBUG=sysmem,nofp16 and IR3_SHADER_DEBUG=nofp16 active.
"""
import hashlib
import json
import pathlib
import shlex
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
BASE_IR3 = ROOT / "build/mesa-ir3-cache-r1"
BASE_OVERLAY = ROOT / "build/nir-callee-ssa-ios-r1-20261128/mesa-overlay"
OUT = ROOT / "build/mesa-safe-gmem-r20b-20261219"

GUARD_CODE = r"""/* Phase C-2: Safe per-FBO 32-row aligned GMEM gate for Adreno 540 (lilac). */
extern void sweet_drm_log(const char *fmt, ...) __attribute__((weak_import));

struct sweet_gmem_stats {
   uint64_t gmem_ok;
   uint64_t sysmem_fb;
   uint64_t rej_bo;
   uint64_t rej_tile;
   uint64_t rej_msaa;
   uint64_t rej_img;
   uint64_t rej_zs;
   uint64_t rej_bar;
   uint64_t rej_other;
   uint64_t autotune_bypass;
   uint64_t logged_bo;
};

static struct sweet_gmem_stats sweet_gmem_ctr;

static void
sweet_gmem_maybe_log(bool took_gmem)
{
   if (!sweet_drm_log)
      return;
   uint64_t g = __atomic_load_n(&sweet_gmem_ctr.gmem_ok, __ATOMIC_RELAXED);
   uint64_t s = __atomic_load_n(&sweet_gmem_ctr.sysmem_fb, __ATOMIC_RELAXED);
   uint64_t total = g + s;
   if (total == 1 || total == 16 || total == 64 || (total % 256) == 0 ||
       (took_gmem && g == 1)) {
      sweet_drm_log(
         "sweetgl: gmem_stats gmem=%llu sysmem=%llu bo=%llu tile=%llu msaa=%llu img=%llu zs=%llu bar=%llu oth=%llu ab=%llu",
         (unsigned long long)g, (unsigned long long)s,
         (unsigned long long)__atomic_load_n(&sweet_gmem_ctr.rej_bo, __ATOMIC_RELAXED),
         (unsigned long long)__atomic_load_n(&sweet_gmem_ctr.rej_tile, __ATOMIC_RELAXED),
         (unsigned long long)__atomic_load_n(&sweet_gmem_ctr.rej_msaa, __ATOMIC_RELAXED),
         (unsigned long long)__atomic_load_n(&sweet_gmem_ctr.rej_img, __ATOMIC_RELAXED),
         (unsigned long long)__atomic_load_n(&sweet_gmem_ctr.rej_zs, __ATOMIC_RELAXED),
         (unsigned long long)__atomic_load_n(&sweet_gmem_ctr.rej_bar, __ATOMIC_RELAXED),
         (unsigned long long)__atomic_load_n(&sweet_gmem_ctr.rej_other, __ATOMIC_RELAXED),
         (unsigned long long)__atomic_load_n(&sweet_gmem_ctr.autotune_bypass, __ATOMIC_RELAXED));
   }
}

static bool
sweet_surf_gmem_aligned(const struct pipe_surface *psurf,
                        const struct pipe_framebuffer_state *pfb)
{
   if (!psurf || !psurf->texture || psurf->u.tex.first_layer != psurf->u.tex.last_layer) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_other, 1, __ATOMIC_RELAXED);
      return false;
   }
   struct pipe_resource *prsc = psurf->texture;
   struct fd_resource *rsc = fd_resource(prsc);
   if (!rsc || !rsc->bo) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_bo, 1, __ATOMIC_RELAXED);
      return false;
   }
   if (prsc->nr_samples > 1 || prsc->nr_storage_samples > 1) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_msaa, 1, __ATOMIC_RELAXED);
      return false;
   }
   if (prsc->target != PIPE_TEXTURE_2D && prsc->target != PIPE_TEXTURE_RECT) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_other, 1, __ATOMIC_RELAXED);
      return false;
   }
   if (rsc->stencil) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_zs, 1, __ATOMIC_RELAXED);
      return false;
   }
   if (fd_resource_tile_mode(prsc, psurf->u.tex.level) != 0) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_tile, 1, __ATOMIC_RELAXED);
      return false;
   }
   const uint32_t level = psurf->u.tex.level;
   const uint32_t layer = psurf->u.tex.first_layer;
   const uint32_t pitch = fd_resource_pitch(rsc, level);
   const uint64_t offset = fd_resource_offset(rsc, level, layer);
   const uint64_t bo_size = fd_bo_size(rsc->bo);
   const uint32_t surf_h = u_minify(prsc->height0, level);
   const uint32_t aligned_h = ALIGN(MAX2(surf_h, pfb->height), 32);
   if (!pitch || offset >= bo_size ||
       (uint64_t)aligned_h * (uint64_t)pitch > bo_size - offset) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_bo, 1, __ATOMIC_RELAXED);
      if (sweet_drm_log &&
          __atomic_fetch_add(&sweet_gmem_ctr.logged_bo, 1, __ATOMIC_RELAXED) < 6) {
         sweet_drm_log(
            "sweetgl: gmem_rej_bo w=%u h=%u ah=%u pitch=%u off=%llu bo=%llu need=%llu",
            pfb->width, surf_h, aligned_h, pitch,
            (unsigned long long)offset,
            (unsigned long long)bo_size,
            (unsigned long long)((uint64_t)aligned_h * (uint64_t)pitch));
      }
      return false;
   }
   return true;
}

static bool
sweet_a5xx_safe_gmem_batch(const struct fd_batch *batch)
   __attribute__((no_thread_safety_analysis))
{
   static int enabled = -1;
   if (enabled < 0) {
      const char *env = getenv("SWEETGL_SAFE_GMEM");
      enabled = (!env || env[0] != '0') ? 1 : 0;
   }
   if (!enabled) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_other, 1, __ATOMIC_RELAXED);
      return false;
   }
   const struct fd_context *ctx = batch->ctx;
   if (!ctx || !ctx->screen || ctx->screen->gen != 5) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_other, 1, __ATOMIC_RELAXED);
      return false;
   }
   if (batch->nondraw || batch->tessellation || !batch->num_draws) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_other, 1, __ATOMIC_RELAXED);
      return false;
   }
   if (batch->barrier) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_bar, 1, __ATOMIC_RELAXED);
      return false;
   }
   const struct pipe_framebuffer_state *pfb = &batch->framebuffer;
   if (pfb->samples > 1) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_msaa, 1, __ATOMIC_RELAXED);
      return false;
   }
   if (pfb->nr_cbufs == 0 || !pfb->width || !pfb->height) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_other, 1, __ATOMIC_RELAXED);
      return false;
   }
   if (pfb->zsbuf) {
      __atomic_fetch_add(&sweet_gmem_ctr.rej_zs, 1, __ATOMIC_RELAXED);
      return false;
   }
   for (unsigned s = 0; s < PIPE_SHADER_TYPES; s++) {
      if (ctx->shaderimg[s].enabled_mask || ctx->shaderbuf[s].enabled_mask) {
         __atomic_fetch_add(&sweet_gmem_ctr.rej_img, 1, __ATOMIC_RELAXED);
         return false;
      }
   }
   for (unsigned i = 0; i < pfb->nr_cbufs; i++) {
      if (pfb->cbufs[i] && !sweet_surf_gmem_aligned(pfb->cbufs[i], pfb))
         return false;
   }
   return true;
}

"""


def sha(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    assert sys.platform == "darwin"
    assert not OUT.exists(), f"{OUT} already exists"
    OUT.mkdir(parents=True)

    src_in = ROOT / "deps/mesa/src/gallium/drivers/freedreno/freedreno_gmem.c"
    src_out = OUT / "sources/src/gallium/drivers/freedreno/freedreno_gmem.c"
    src_out.parent.mkdir(parents=True)

    text = src_in.read_text()
    orig_sha = sha(src_in)
    marker = "   if (FD_DBG(SYSMEM))\n      sysmem = true;"
    assert text.count(marker) == 1, "FD_DBG(SYSMEM) marker not unique"

    anchor = "void\nfd_gmem_render_tiles("
    idx = text.find(anchor)
    assert idx > 0, "fd_gmem_render_tiles not found"

    patched = text[:idx] + GUARD_CODE + text[idx:]
    repl = (
        "   bool sweet_safe_gmem = false;\n"
        "   if (FD_DBG(SYSMEM)) {\n"
        "      sweet_safe_gmem = sweet_a5xx_safe_gmem_batch(batch);\n"
        "      if (!sweet_safe_gmem)\n"
        "         sysmem = true;\n"
        "      else if (sysmem)\n"
        "         __atomic_fetch_add(&sweet_gmem_ctr.autotune_bypass, 1, __ATOMIC_RELAXED);\n"
        "   }"
    )
    patched = patched.replace(marker, repl, 1)
    assert "ctx->stats.batch_gmem++;" in patched
    patched = patched.replace(
        "ctx->stats.batch_gmem++;",
        "ctx->stats.batch_gmem++;\n"
        "      __atomic_fetch_add(&sweet_gmem_ctr.gmem_ok, 1, __ATOMIC_RELAXED);\n"
        "      sweet_gmem_maybe_log(true);",
        1,
    )
    assert "ctx->stats.batch_sysmem++;" in patched
    patched = patched.replace(
        "ctx->stats.batch_sysmem++;",
        "ctx->stats.batch_sysmem++;\n"
        "      __atomic_fetch_add(&sweet_gmem_ctr.sysmem_fb, 1, __ATOMIC_RELAXED);\n"
        "      sweet_gmem_maybe_log(false);",
        1,
    )
    src_out.write_text(patched)
    patched_sha = sha(src_out)

    cc = json.loads((BASE_IR3 / "compile_commands.json").read_text())
    row = [x for x in cc if x["file"].endswith("freedreno_gmem.c")][0]
    flags = shlex.split(row["command"])
    flags = flags[: flags.index("-MD")]
    obj = OUT / "freedreno_gmem.c.o"
    cmd = [*flags, "-I", str(src_in.parent), "-c", str(src_out), "-o", str(obj)]
    res = subprocess.run(cmd, cwd=str(BASE_IR3), capture_output=True, text=True)
    (OUT / "compile.log").write_text(res.stdout + res.stderr)
    assert res.returncode == 0, res.stderr
    arch = subprocess.check_output(["xcrun", "lipo", "-info", str(obj)], text=True)
    assert "arm64" in arch, arch

    overlay = OUT / "mesa-overlay"
    overlay.mkdir()
    target_rel = "src/gallium/drivers/freedreno/libfreedreno.a"

    def populate(orig: pathlib.Path, dest: pathlib.Path, rel: str = "") -> None:
        for item in orig.iterdir():
            name = (rel + "/" + item.name).lstrip("/")
            if name in (target_rel, "nir-callee-local-ssa-inputs.json"):
                continue
            d = dest / item.name
            if item.is_dir() and target_rel.startswith(name + "/"):
                d.mkdir()
                populate(item, d, name)
            else:
                d.symlink_to(item, target_is_directory=item.is_dir())

    populate(BASE_OVERLAY, overlay)
    ar_orig = BASE_OVERLAY / target_rel
    ar_new = overlay / target_rel
    shutil.copy2(ar_orig, ar_new)
    old_members = subprocess.check_output(["xcrun", "ar", "t", str(ar_orig)], text=True).splitlines()
    assert old_members.count("freedreno_gmem.c.o") == 1
    subprocess.check_call(["xcrun", "ar", "r", str(ar_new), str(obj)])
    new_members = subprocess.check_output(["xcrun", "ar", "t", str(ar_new)], text=True).splitlines()
    assert old_members == new_members, "Archive members changed"
    assert sha(src_in) == orig_sha, "Original freedreno_gmem.c modified!"

    manifest = {
        "revision": 1,
        "phase": "C-2",
        "base_overlay": str(BASE_OVERLAY.relative_to(ROOT)),
        "orig_freedreno_gmem_sha256": orig_sha,
        "patched_freedreno_gmem_sha256": patched_sha,
        "obj_bytes": obj.stat().st_size,
        "obj_sha256": sha(obj),
        "orig_libfreedreno_sha256": sha(ar_orig),
        "new_libfreedreno_sha256": sha(ar_new),
        "overlay": str(overlay.relative_to(ROOT)),
    }
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(json.dumps(manifest))


if __name__ == "__main__":
    main()
