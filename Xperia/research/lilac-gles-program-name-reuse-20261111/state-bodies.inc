/* GL names belong to this non-sharing EAGL/Mesa context, never the process. */
#define RECT_MAX 64
#define TEXSZ_MAX 8192
#define UNITS 16
#define PROG_MAX 4096
#define FBFETCH_MAX 512
struct copied {
    IOSurfaceRef surface;
    struct scu_cache cache;
    GLenum format, type;
};
struct sgl_render_state {
    struct { GLuint shader; char sampler[32], compiled_sampler[32]; bool source_rect, compiled_rect; } rect_shaders_[RECT_MAX];
    struct { GLuint program; GLint scale, sampler; } rect_programs_[RECT_MAX];
    int n_rect_shaders_, n_rect_programs_;
    uint16_t tex_w_[TEXSZ_MAX], tex_h_[TEXSZ_MAX];
    GLuint unit_2d_[UNITS], unit_rect_[UNITS], unit_held_[UNITS];
    struct copied copies_[TEXSZ_MAX];
    uint8_t tex_argb_[TEXSZ_MAX];
    uint16_t prog_units_[PROG_MAX];
    struct { GLuint shader; bool source_fetch, compiled_fetch; } fbfetch_shaders_[FBFETCH_MAX];
    int n_fbfetch_shaders_;
    GLint fbfetch_sampler_[PROG_MAX], fbfetch_scale_[PROG_MAX];
    bool fbfetch_pending_;
};
static struct sgl_render_state *sgl_state_create(void)
{
    return calloc(1, sizeof(struct sgl_render_state));
}
static void sgl_state_dispose(struct sgl_render_state *state)
{
    if (!state) return;
    for (unsigned i=0; i<TEXSZ_MAX; ++i)
        if (state->copies_[i].surface) CFRelease(state->copies_[i].surface);
    free(state);
}

struct sgl_context {
	void *rctx;                     /* = this; CA reads {rctx, disp[]} from macro */
	void *disp[SGL_SLOTS];
	id eagl;
	unsigned api;
	struct sweetgl_ctx *ctx;
	struct sgl_error_state errors;
	struct sgl_render_state *render;
};

__thread void *sgl_current;
/* Valid GLI callers have a context-owned state; diagnostic error scopes never use these. */
#define SGL_STATE (((struct sgl_context *)sgl_current)->render)
#define rect_shaders (SGL_STATE->rect_shaders_)
#define rect_programs (SGL_STATE->rect_programs_)
#define n_rect_shaders (SGL_STATE->n_rect_shaders_)
#define n_rect_programs (SGL_STATE->n_rect_programs_)
#define tex_w (SGL_STATE->tex_w_)
#define tex_h (SGL_STATE->tex_h_)
#define unit_2d (SGL_STATE->unit_2d_)
#define unit_rect (SGL_STATE->unit_rect_)
#define unit_held (SGL_STATE->unit_held_)
#define copies (SGL_STATE->copies_)
#define tex_argb (SGL_STATE->tex_argb_)
#define prog_units (SGL_STATE->prog_units_)
#define fbfetch_shaders (SGL_STATE->fbfetch_shaders_)
#define n_fbfetch_shaders (SGL_STATE->n_fbfetch_shaders_)
#define fbfetch_sampler (SGL_STATE->fbfetch_sampler_)
#define fbfetch_scale (SGL_STATE->fbfetch_scale_)
#define fbfetch_pending (SGL_STATE->fbfetch_pending_)


void sgl_bind(void *rctx)
{
	struct sgl_context *c = rctx;
	if (sweetgl_make_current(c ? c->ctx : NULL))
		sgl_current = c;
}
static int active_unit(void)
{
	GLint active = GL_TEXTURE0;
	glGetIntegerv(GL_ACTIVE_TEXTURE, &active);
	return (active - GL_TEXTURE0) & (UNITS - 1);
}
GLenum sgl_tgt(GLenum target)
{
	int u = active_unit();
	GLuint want = target == GL_TEXTURE_2D ? unit_2d[u] : unit_rect[u];
	if (unit_held[u] != want) {
		glBindTexture(GL_TEXTURE_2D, want);
		unit_held[u] = want;
	}
	return GL_TEXTURE_2D;
}
static void tex_size_bound(GLenum target, GLint level, GLsizei w, GLsizei h)
{
	GLint tex = 0;
	if (level != 0 || (target != GL_TEXTURE_2D && target != 0x84F5)) {
		return;
	}
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex);
	if (tex > 0 && tex < TEXSZ_MAX) {
		tex_w[tex] = (uint16_t)w;
		tex_h[tex] = (uint16_t)h;
	}
}
static void copy_forget(GLuint tex)
{
	if (tex < TEXSZ_MAX) {
		if (copies[tex].surface != NULL)
			CFRelease(copies[tex].surface);
		memset(&copies[tex], 0, sizeof(copies[tex]));
	}
}
static void set_swizzle(GLenum target, bool argb)
{
	GLuint tex = unit_held[active_unit()];
	if (tex >= TEXSZ_MAX || tex_argb[tex] == argb) {
		return;
	}
	tex_argb[tex] = argb;
	glTexParameteri(target, GL_TEXTURE_SWIZZLE_R, argb ? GL_ALPHA : GL_RED);
	glTexParameteri(target, GL_TEXTURE_SWIZZLE_G, argb ? GL_BLUE : GL_GREEN);
	glTexParameteri(target, GL_TEXTURE_SWIZZLE_B, argb ? GL_GREEN : GL_BLUE);
	glTexParameteri(target, GL_TEXTURE_SWIZZLE_A, argb ? GL_RED : GL_ALPHA);
}
void sgl_BindTexture(void *rctx, GLenum target, GLuint texture)
{
	SGL_CUR(rctx);
	if (target == GL_TEXTURE_2D || target == 0x84F5) {
		int u = active_unit();
		*(target == GL_TEXTURE_2D ? &unit_2d[u] : &unit_rect[u]) = texture;
		unit_held[u] = texture;
		glBindTexture(GL_TEXTURE_2D, texture);
	} else {
		glBindTexture(target, texture);
	}
	SGL_POST(5);
}
void sgl_DeleteTextures(void *rctx, GLsizei n, const GLuint *textures)
{
	SGL_CUR(rctx);
	for (GLsizei i = 0; i < n; i++) {
		copy_forget(textures[i]);
		if (textures[i] < TEXSZ_MAX) {
			tex_argb[textures[i]] = 0;      /* a reused name starts unswizzled */
		}
		for (int u = 0; u < UNITS; u++) {
			if (unit_2d[u] == textures[i]) {
				unit_2d[u] = 0;
			}
			if (unit_rect[u] == textures[i]) {
				unit_rect[u] = 0;
			}
			if (unit_held[u] == textures[i]) {
				unit_held[u] = 0;
			}
		}
	}
	glDeleteTextures(n, textures);
	SGL_POST(59);
}
