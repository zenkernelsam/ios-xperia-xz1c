// _jv_tsd_dec_ctx_fini @ 0x1003c21b0
__int64 jv_tsd_dec_ctx_fini()
{
  void *v0; // x0

  v0 = pthread_getspecific(qword_100802FA8);
  jv_mem_free(v0);
  return pthread_setspecific(qword_100802FA8, 0);
}
