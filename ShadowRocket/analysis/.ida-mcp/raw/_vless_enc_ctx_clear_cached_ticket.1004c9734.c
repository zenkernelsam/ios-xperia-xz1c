// _vless_enc_ctx_clear_cached_ticket @ 0x1004c9734
pthread_mutex_t *__fastcall vless_enc_ctx_clear_cached_ticket(pthread_mutex_t *result)
{
  pthread_mutex_t *v1; // x19

  if ( result )
  {
    v1 = result;
    result = (pthread_mutex_t *)pthread_mutex_lock(result + 4);
    if ( !(_DWORD)result )
    {
      LODWORD(v1[5].__sig) = 0;
      *(_QWORD *)&v1[6].__opaque[16] = 0;
      sub_1002DC078((char *)&v1[5].__sig + 4, 64);
      sub_1002DC078((char *)&v1[6].__sig + 4, 16);
      return (pthread_mutex_t *)pthread_mutex_unlock(v1 + 4);
    }
  }
  return result;
}
