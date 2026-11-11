struct sweetgl_ctx * sweetgl_create(int api, struct sweetgl_ctx *share)
{
	if (!sweetgl_init()) {
		return NULL;
	}
	struct st_context_attribs attribs = {
		.profile = API_OPENGLES2,
		.major = api >= 3 ? 3 : 2,
		.minor = api >= 3 ? 1 : 0,      /* 3.1: glGetTexLevelParameteriv (eagl.c rect textures) */
	};
	enum st_context_error err = ST_CONTEXT_SUCCESS;
	struct st_context *st = st_api_create_context(fscreen, &attribs, &err, share ? share->st : NULL);
	if (st == NULL) {
		sweet_drm_log("sweetgl: GLES %d context failed: %d", attribs.major, err);
		return NULL;
	}
	bool reuse=sweetgl_prepare_shader_names(st,share==NULL);
	struct sweetgl_ctx *c = calloc(1, sizeof(*c));
	if (!c) { st_destroy_context(st); return NULL; }
	pthread_mutex_lock(&init_lock);
	if (next_context_identity) c->identity=next_context_identity++;
	pthread_mutex_unlock(&init_lock);
	c->st = st;
	c->api = attribs.major;
	st->frontend_context = c;
	sweet_drm_log("sweetgl: shader names context=%llu fresh=%u reuse=%u",(unsigned long long)c->identity,share==NULL,reuse);
	return c;
}
bool sweetgl_make_current(struct sweetgl_ctx *c)
{
	bool ok=st_api_make_current(c ? c->st : NULL, NULL, NULL);
	if (ok) current_context=c;
	return ok;
}
void sweetgl_destroy(struct sweetgl_ctx *c)
{
	if (c == NULL) {
		return;
	}
	if (st_api_get_current() == c->st) {
		st_api_make_current(NULL, NULL, NULL);
	}
	if (current_context==c) current_context=NULL;
	st_destroy_context(c->st);
	free(c);
}
uint64_t sweetgl_current_identity(void)
{
    return current_context && st_api_get_current()==current_context->st ? current_context->identity : 0;
}
