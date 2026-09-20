// _jv_tsd_dec_ctx_init @ 0x1003c21e0
__int64 jv_tsd_dec_ctx_init()
{
  if ( pthread_key_create((pthread_key_t *)&qword_100802FA8, jv_mem_free) )
    sub_100523620();
  return atexit((void (*)(void))jv_tsd_dec_ctx_fini);
}
