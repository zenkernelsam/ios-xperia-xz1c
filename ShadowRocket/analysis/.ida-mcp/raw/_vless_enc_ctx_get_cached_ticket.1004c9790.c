// _vless_enc_ctx_get_cached_ticket @ 0x1004c9790
__int64 __fastcall vless_enc_ctx_get_cached_ticket(__int64 a1, _OWORD *a2, _OWORD *a3, __int64 a4)
{
  __int64 v4; // x23
  __int128 v9; // q0
  __int128 v10; // q1
  __int128 v11; // q3

  v4 = 0;
  if ( a1 && a2 && a3 )
  {
    if ( pthread_mutex_lock((pthread_mutex_t *)(a1 + 256)) )
    {
      return 0;
    }
    else
    {
      if ( *(_DWORD *)(a1 + 320)
        && (*(_QWORD *)(a1 + 408) > a4
         || (*(_DWORD *)(a1 + 320) = 0,
             *(_QWORD *)(a1 + 408) = 0,
             sub_1002DC078(a1 + 324, 64),
             sub_1002DC078(a1 + 388, 16),
             *(_DWORD *)(a1 + 320)))
        && *(_QWORD *)(a1 + 408) > a4 )
      {
        v9 = *(_OWORD *)(a1 + 324);
        v10 = *(_OWORD *)(a1 + 340);
        v11 = *(_OWORD *)(a1 + 372);
        a2[2] = *(_OWORD *)(a1 + 356);
        a2[3] = v11;
        *a2 = v9;
        a2[1] = v10;
        *a3 = *(_OWORD *)(a1 + 388);
        v4 = 1;
      }
      else
      {
        v4 = 0;
      }
      pthread_mutex_unlock((pthread_mutex_t *)(a1 + 256));
    }
  }
  return v4;
}
