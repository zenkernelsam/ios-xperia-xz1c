// _ZSTDMT_freeCCtx @ 0x10051e25c
__int64 __fastcall ZSTDMT_freeCCtx(__int64 a1)
{
  void (__fastcall *v2)(__int64); // x21
  __int64 v3; // x20
  void *v4; // x1
  void (__fastcall *v5)(_QWORD); // x8
  void (__fastcall *v6)(_QWORD, __int64); // x8

  if ( !a1 )
    return 0;
  if ( (*(_BYTE *)(a1 + 3160) & 1) == 0 )
    POOL_free(*(_QWORD *)a1);
  sub_10051E39C(a1);
  sub_10051E4C4(*(void **)(a1 + 8));
  sub_10051E54C(*(pthread_mutex_t **)(a1 + 16));
  sub_10051E628(*(_QWORD *)(a1 + 24));
  sub_10051E54C(*(pthread_mutex_t **)(a1 + 32));
  v2 = *(void (__fastcall **)(__int64))(a1 + 640);
  v3 = *(_QWORD *)(a1 + 648);
  pthread_mutex_destroy((pthread_mutex_t *)(a1 + 352));
  pthread_cond_destroy((pthread_cond_t *)(a1 + 416));
  pthread_mutex_destroy((pthread_mutex_t *)(a1 + 2896));
  pthread_cond_destroy((pthread_cond_t *)(a1 + 2960));
  if ( *(_QWORD *)(a1 + 728) )
  {
    if ( !v2 )
    {
      free(*(void **)(a1 + 728));
      v4 = *(void **)(a1 + 744);
      if ( !v4 )
        goto LABEL_12;
      goto LABEL_11;
    }
    v2(v3);
  }
  v4 = *(void **)(a1 + 744);
  if ( v4 )
  {
    if ( v2 )
    {
      v2(v3);
      goto LABEL_12;
    }
LABEL_11:
    free(v4);
  }
LABEL_12:
  ZSTD_freeCDict(*(_QWORD **)(a1 + 3144));
  if ( *(_QWORD *)(a1 + 328) )
  {
    v5 = *(void (__fastcall **)(_QWORD))(a1 + 3128);
    if ( v5 )
      v5(*(_QWORD *)(a1 + 3136));
    else
      free(*(void **)(a1 + 328));
  }
  v6 = *(void (__fastcall **)(_QWORD, __int64))(a1 + 3128);
  if ( v6 )
    v6(*(_QWORD *)(a1 + 3136), a1);
  else
    free((void *)a1);
  return 0;
}
