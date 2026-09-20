// _nghttp3_conn_on_settings_entry_received @ 0x100462e1c
__int64 __fastcall nghttp3_conn_on_settings_entry_received(__int64 a1, __int64 a2)
{
  __int64 *v2; // x8
  __int64 v3; // x9
  unsigned __int64 v5; // x8
  __int64 v6; // x1
  unsigned __int64 v7; // x8
  __int64 v8; // x1
  __int64 v9; // x8

  v2 = *(__int64 **)(a2 + 16);
  v3 = *v2;
  if ( *v2 > 5 )
  {
    if ( v3 > 7 )
    {
      if ( v3 == 8 )
      {
        if ( !*(_DWORD *)(a1 + 2104) )
        {
          v9 = v2[1];
          if ( v9 != 1 && (v9 || *(_BYTE *)(a1 + 2384)) )
            return 4294966688LL;
          *(_BYTE *)(a1 + 2384) = v9;
        }
      }
      else if ( v3 == 51 )
      {
        v7 = v2[1];
        if ( v7 > 1 )
          return 4294966688LL;
        *(_BYTE *)(a1 + 2385) = v7;
      }
    }
    else if ( v3 == 6 )
    {
      *(_QWORD *)(a1 + 2360) = v2[1];
    }
    else if ( v3 == 7 )
    {
      if ( *(_QWORD *)(a1 + 2376) )
        return 4294966688LL;
      v5 = v2[1];
      if ( v5 )
      {
        *(_QWORD *)(a1 + 2376) = v5;
        if ( v5 >= 0x64 )
          v6 = 100;
        else
          v6 = v5;
        nghttp3_qpack_encoder_set_max_blocked_streams(a1 + 656, v6);
      }
    }
  }
  else
  {
    if ( (unsigned __int64)(v3 - 2) < 4 )
      return 4294966688LL;
    if ( v3 == 1 )
    {
      if ( *(_QWORD *)(a1 + 2368) )
        return 4294966688LL;
      v8 = v2[1];
      if ( v8 )
      {
        *(_QWORD *)(a1 + 2368) = v8;
        nghttp3_qpack_encoder_set_max_dtable_capacity(a1 + 656);
      }
    }
  }
  return 0;
}
