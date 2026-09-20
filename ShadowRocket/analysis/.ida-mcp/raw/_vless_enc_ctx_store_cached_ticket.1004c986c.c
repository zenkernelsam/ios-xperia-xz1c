// _vless_enc_ctx_store_cached_ticket @ 0x1004c986c
pthread_mutex_t *__fastcall vless_enc_ctx_store_cached_ticket(
        pthread_mutex_t *result,
        __int128 *a2,
        _OWORD *a3,
        __int64 a4)
{
  pthread_mutex_t *v7; // x19
  __int128 v8; // q0
  __int128 v9; // q1
  __int128 v10; // q3

  if ( result && a2 && a3 )
  {
    v7 = result;
    result = (pthread_mutex_t *)pthread_mutex_lock(result + 4);
    if ( !(_DWORD)result )
    {
      v8 = *a2;
      v9 = a2[1];
      v10 = a2[3];
      *(_OWORD *)&v7[5].__opaque[28] = a2[2];
      *(_OWORD *)&v7[5].__opaque[44] = v10;
      *(_OWORD *)((char *)&v7[5].__sig + 4) = v8;
      *(_OWORD *)&v7[5].__opaque[12] = v9;
      *(_OWORD *)((char *)&v7[6].__sig + 4) = *a3;
      *(_QWORD *)&v7[6].__opaque[16] = a4;
      LODWORD(v7[5].__sig) = 1;
      return (pthread_mutex_t *)pthread_mutex_unlock(v7 + 4);
    }
  }
  return result;
}
