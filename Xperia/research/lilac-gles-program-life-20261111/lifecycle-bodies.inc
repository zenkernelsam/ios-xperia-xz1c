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


static const char rect_prelude[] =
    "#define sampler2DRect sampler2D\n"
    "#define texture2DRect(s, c) texture2D(s, (c) * sgl_rect_scale)\n"
    "uniform highp vec2 sgl_rect_scale;\n";

#define H(o) ((GLuint)(uintptr_t)(o))
void sgl_bind(void *rctx)
{
	struct sgl_context *c = rctx;
	if (sweetgl_make_current(c ? c->ctx : NULL))
		sgl_current = c;
}
static uint32_t sgl_native_error(void *unused)
{
    (void)unused;
    return glGetError();
}
static GLenum sgl_visible_error(void)
{
    struct sgl_context *c = sgl_current;
    GLenum error = c ? sgl_error_pop(&c->errors) : GL_NO_ERROR;
    return error == GL_NO_ERROR ? glGetError() : error;
}
static bool sgl_surface_begin(void)
{
    struct sgl_context *c = sgl_current;
    return c && sgl_error_begin(&c->errors, sgl_native_error, NULL);
}
static GLenum sgl_surface_error(void)
{
    struct sgl_context *c = sgl_current;
    struct sgl_error_result result = sgl_error_current(c ? &c->errors : NULL, sgl_native_error, NULL);
    return result.verified ? result.error : UINT32_MAX;
}
static GLenum sgl_surface_end(void)
{
    struct sgl_context *c = sgl_current;
    struct sgl_error_result result = sgl_error_end(c ? &c->errors : NULL, sgl_native_error, NULL);
    return result.verified ? result.error : UINT32_MAX;
}
static void shader_forget(GLuint shader)
{
    for (int i=0;i<n_rect_shaders;)
        if (rect_shaders[i].shader==shader) rect_shaders[i]=rect_shaders[--n_rect_shaders]; else ++i;
    for (int i=0;i<n_fbfetch_shaders;)
        if (fbfetch_shaders[i].shader==shader) fbfetch_shaders[i]=fbfetch_shaders[--n_fbfetch_shaders]; else ++i;
}
static void shader_reap(void)
{
    for (int i=0;i<n_rect_shaders;)
        if (!glIsShader(rect_shaders[i].shader)) shader_forget(rect_shaders[i].shader); else ++i;
    for (int i=0;i<n_fbfetch_shaders;)
        if (!glIsShader(fbfetch_shaders[i].shader)) shader_forget(fbfetch_shaders[i].shader); else ++i;
}
static bool shader_stage(GLuint shader,const char *sampler,bool fetch)
{
    shader_reap();
    int r=-1,f=-1;
    for(int i=0;i<n_rect_shaders;++i)if(rect_shaders[i].shader==shader)r=i;
    for(int i=0;i<n_fbfetch_shaders;++i)if(fbfetch_shaders[i].shader==shader)f=i;
    if((sampler && r<0 && n_rect_shaders==RECT_MAX)||(fetch && f<0 && n_fbfetch_shaders==FBFETCH_MAX))return false;
    if(sampler && r<0){r=n_rect_shaders++;memset(&rect_shaders[r],0,sizeof(rect_shaders[r]));rect_shaders[r].shader=shader;}
    if(fetch && f<0){f=n_fbfetch_shaders++;memset(&fbfetch_shaders[f],0,sizeof(fbfetch_shaders[f]));fbfetch_shaders[f].shader=shader;}
    if(r>=0){rect_shaders[r].source_rect=sampler!=NULL;snprintf(rect_shaders[r].sampler,sizeof(rect_shaders[r].sampler),"%s",sampler?sampler:"");}
    if(f>=0)fbfetch_shaders[f].source_fetch=fetch;
    return true;
}
static void shader_compiled(GLuint shader,bool success)
{
    for(int i=0;i<n_rect_shaders;){
        if(rect_shaders[i].shader!=shader){++i;continue;}
        rect_shaders[i].compiled_rect=success && rect_shaders[i].source_rect;
        snprintf(rect_shaders[i].compiled_sampler,sizeof(rect_shaders[i].compiled_sampler),"%s",rect_shaders[i].compiled_rect?rect_shaders[i].sampler:"");
        if(!rect_shaders[i].source_rect && !rect_shaders[i].compiled_rect)rect_shaders[i]=rect_shaders[--n_rect_shaders];else ++i;
    }
    for(int i=0;i<n_fbfetch_shaders;){
        if(fbfetch_shaders[i].shader!=shader){++i;continue;}
        fbfetch_shaders[i].compiled_fetch=success && fbfetch_shaders[i].source_fetch;
        if(!fbfetch_shaders[i].source_fetch && !fbfetch_shaders[i].compiled_fetch)fbfetch_shaders[i]=fbfetch_shaders[--n_fbfetch_shaders];else ++i;
    }
}
static void program_forget(GLuint program)
{
    for(int i=0;i<n_rect_programs;)
        if(rect_programs[i].program==program)rect_programs[i]=rect_programs[--n_rect_programs];else ++i;
    if(program<PROG_MAX){prog_units[program]=0;fbfetch_sampler[program]=fbfetch_scale[program]=0;}
}
static void program_reap(void)
{
    for(int i=0;i<n_rect_programs;)
        if(!glIsProgram(rect_programs[i].program))program_forget(rect_programs[i].program);else ++i;
}
GLhandleARB sgl_CreateShaderObjectARB(void *rctx,GLenum type)
{
    SGL_CUR(rctx);shader_reap();GLuint name=glCreateShader(type);if(name)shader_forget(name);return (GLhandleARB)(uintptr_t)name;
}
GLhandleARB sgl_CreateProgramObjectARB(void *rctx)
{
    SGL_CUR(rctx);program_reap();GLuint name=glCreateProgram();if(name)program_forget(name);return (GLhandleARB)(uintptr_t)name;
}
void sgl_UseProgramObjectARB(void *rctx,GLhandleARB program)
{
    SGL_CUR(rctx);GLint prior=0;glGetIntegerv(GL_CURRENT_PROGRAM,&prior);glUseProgram(H(program));
    if(prior>0 && !glIsProgram((GLuint)prior))program_forget((GLuint)prior);
}
void sgl_Uniform1i(void *rctx,GLint location,GLint value)
{
    SGL_CUR(rctx);glUniform1i(location,value);
    GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
    if(program>0 && program<PROG_MAX)prog_units[program]=0;
}
void sgl_Uniform1iv(void *rctx,GLint location,GLsizei count,const GLint *value)
{
    SGL_CUR(rctx);glUniform1iv(location,count,value);
    GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
    if(program>0 && program<PROG_MAX)prog_units[program]=0;
}
void sgl_DeleteObjectARB(void *rctx, GLhandleARB obj)
{
	SGL_CUR(rctx);
	if (glIsProgram(H(obj))) {
		glDeleteProgram(H(obj));
		if (!glIsProgram(H(obj))) program_forget(H(obj));
	} else {
		glDeleteShader(H(obj));
		if (!glIsShader(H(obj))) shader_forget(H(obj));
	}
}
void sgl_ShaderSourceARB(void *rctx, GLhandleARB shader, GLsizei count, const GLcharARB **string, const GLint *length)
{
	SGL_CUR(rctx);
	size_t n = 0;
	for (GLsizei i = 0; i < count; i++) {
		n += length && length[i] >= 0 ? (size_t)length[i] : strlen(string[i]);
	}
	char *src = malloc(n + sizeof(rect_prelude) + 1), *p = src;
	for (GLsizei i = 0; i < count; i++) {
		size_t l = length && length[i] >= 0 ? (size_t)length[i] : strlen(string[i]);
		memcpy(p, string[i], l);
		p += l;
	}
	*p = 0;
	/*
	 * CA's inverted-mask shader uses coord_arg (clamp bounds) without
	 * declaring it; Apple's compiler takes that, Mesa's does not.
	 */
	const char *extra = strstr(src, "coord_arg") && !strstr(src, "vec4 coord_arg") ?
	    "uniform highp vec4 coord_arg;\n" : "";
	size_t extra_len = strlen(extra);
	if (extra_len) {
		src = realloc(src, n + sizeof(rect_prelude) + extra_len + 1);
		size_t at = strncmp(src, "#version", 8) == 0 && strchr(src, '\n') ? (size_t)(strchr(src, '\n') - src + 1) : 0;
		memmove(src + at + extra_len, src + at, n - at + 1);
		memcpy(src + at, extra, extra_len);
		n += extra_len;
	}
	const char *rect = strstr(src, "sampler2DRect");
	char rect_sampler[32] = {0};
	if (rect != NULL) {
		const char *name = rect + strlen("sampler2DRect");
		while (*name == ' ' || *name == '\t') {
			name++;
		}
		size_t l = strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_");
		snprintf(rect_sampler, sizeof(rect_sampler), "%.*s", (int)l, name);
		/* after a leading #version line, if any */
		size_t at = strncmp(src, "#version", 8) == 0 && strchr(src, '\n') ? (size_t)(strchr(src, '\n') - src + 1) : 0;
		memmove(src + at + sizeof(rect_prelude) - 1, src + at, n - at + 1);
		memcpy(src + at, rect_prelude, sizeof(rect_prelude) - 1);
	}
	if (strstr(src, "sgl_vcm(") != NULL || strstr(src, "sgl_cm4(") != NULL || strstr(src, "sgl_nop(") != NULL ||
	    strstr(src, "sgl_vblur(") != NULL) {
		src = texfn_rewrite(src);
	}
	bool fetch = strstr(src, "GL_EXT_shader_framebuffer_fetch") != NULL || strstr(src, "gl_LastFragData") != NULL;
	if (fetch) src = fbfetch_rewrite(src);
	if (dump_shaders) {
		/* whole source, in 400-byte pieces (log lines are 512 bytes) */
		sweet_drm_log("sweetgl: shader %u source (%zu bytes):", H(shader), strlen(src));
		for (size_t i = 0, l = strlen(src); i < l; i += 400) {
			sweet_drm_log("sweetgl:   | %.400s", src + i);
		}
	}
	const GLchar *one = src;
	if (sgl_surface_begin()) {
		glShaderSource(H(shader), 1, &one, NULL);
		GLenum error = sgl_surface_end();
		if (!error && !shader_stage(H(shader),rect ? rect_sampler : NULL,fetch))
			sweet_drm_log("sweetgl: shader lifecycle capacity exhausted shader=%u",H(shader));
	}
	free(src);
}
static void rect_link(GLuint program)
{
	program_reap();
	GLuint attached[8];
	GLsizei na = 0;
	glGetAttachedShaders(program, 8, &na, attached);
	for (GLsizei a = 0; a < na; a++) {
		for (int i = 0; i < n_rect_shaders; i++) {
			if (rect_shaders[i].shader == attached[a] && rect_shaders[i].compiled_rect && n_rect_programs < RECT_MAX) {
				rect_programs[n_rect_programs].program = program;
				rect_programs[n_rect_programs].scale = glGetUniformLocation(program, "sgl_rect_scale");
				rect_programs[n_rect_programs].sampler = glGetUniformLocation(program, rect_shaders[i].compiled_sampler);
				n_rect_programs++;
				return;
			}
		}
	}
}
static void fbfetch_link(GLuint program)
{
	GLuint attached[8];
	GLsizei na = 0;
	if (program >= PROG_MAX) {
		return;
	}
	fbfetch_sampler[program] = fbfetch_scale[program] = 0;
	glGetAttachedShaders(program, 8, &na, attached);
	for (GLsizei a = 0; a < na; a++) {
		for (int i = 0; i < n_fbfetch_shaders; i++) {
			if (fbfetch_shaders[i].shader == attached[a] && fbfetch_shaders[i].compiled_fetch) {
				fbfetch_sampler[program] = glGetUniformLocation(program, "sgl_fb") + 1;
				fbfetch_scale[program] = glGetUniformLocation(program, "sgl_fb_scale") + 1;
				return;
			}
		}
	}
}
void sgl_CompileShaderARB(void *rctx, GLhandleARB shader)
{
	SGL_CUR(rctx);
	glCompileShader(H(shader));
	GLint ok = 0;
	glGetShaderiv(H(shader), GL_COMPILE_STATUS, &ok);
	shader_compiled(H(shader),ok!=0);
	if (!ok) {
		static char log[1024], src[4096];
		glGetShaderInfoLog(H(shader), sizeof(log), NULL, log);
		glGetShaderSource(H(shader), sizeof(src), NULL, src);
		sweet_drm_log("sweetgl: shader %u compile failed: %.400s", H(shader), log);
		for (size_t i = 0, n = strlen(src); i < n; i += 400) {
			sweet_drm_log("sweetgl:   src %.400s", src + i);
		}
	}
}
void sgl_LinkProgramARB(void *rctx, GLhandleARB program)
{
	SGL_CUR(rctx);
	glLinkProgram(H(program));
	GLint ok = 0;
	glGetProgramiv(H(program), GL_LINK_STATUS, &ok);
	if (ok) {
		program_forget(H(program));
		rect_link(H(program));
		fbfetch_link(H(program));
	}
	if (dump_shaders) {
		GLuint sh[4] = {0};
		GLsizei n = 0;
		glGetAttachedShaders(H(program), 4, &n, sh);
		sweet_drm_log("sweetgl: program %u = shaders %u %u", H(program), sh[0], sh[1]);
	}
	if (!ok) {
		static char log[1024];
		glGetProgramInfoLog(H(program), sizeof(log), NULL, log);
		sweet_drm_log("sweetgl: program %u link failed: %.400s", H(program), log);
	}
}
