// _POOL_free @ 0x1004d8bb8
void __fastcall POOL_free(__int64 a1)
{
  unsigned __int64 v2; // x20
  __int64 v3; // x0
  void (__fastcall *v4)(__int64); // x8
  void (__fastcall *v5)(_QWORD, __int64); // x2

  if ( a1 )
  {
    pthread_mutex_lock((pthread_mutex_t *)(a1 + 96));
    *(_DWORD *)(a1 + 256) = 1;
    pthread_mutex_unlock((pthread_mutex_t *)(a1 + 96));
    pthread_cond_broadcast((pthread_cond_t *)(a1 + 160));
    pthread_cond_broadcast((pthread_cond_t *)(a1 + 208));
    if ( *(_QWORD *)(a1 + 32) )
    {
      v2 = 0;
      do
        pthread_join(*(pthread_t *)(*(_QWORD *)(a1 + 24) + 8 * v2++), 0);
      while ( v2 < *(_QWORD *)(a1 + 32) );
    }
    pthread_mutex_destroy((pthread_mutex_t *)(a1 + 96));
    pthread_cond_destroy((pthread_cond_t *)(a1 + 160));
    pthread_cond_destroy((pthread_cond_t *)(a1 + 208));
    v4 = *(void (__fastcall **)(__int64))(a1 + 8);
    v3 = *(_QWORD *)(a1 + 16);
    if ( *(_QWORD *)(a1 + 48) )
    {
      if ( v4 )
        v4(v3);
      else
        free(*(void **)(a1 + 48));
      v4 = *(void (__fastcall **)(__int64))(a1 + 8);
      v3 = *(_QWORD *)(a1 + 16);
    }
    if ( *(_QWORD *)(a1 + 24) )
    {
      if ( v4 )
        v4(v3);
      else
        free(*(void **)(a1 + 24));
    }
    v5 = *(void (__fastcall **)(_QWORD, __int64))(a1 + 8);
    if ( v5 )
      v5(*(_QWORD *)(a1 + 16), a1);
    else
      free((void *)a1);
  }
}
