// _masque_h3_init @ 0x100448bf8
__int64 __fastcall masque_h3_init(__int64 a1)
{
  __int64 result; // x0
  _QWORD *v3; // x20
  __int64 v4; // x0
  __int64 v5; // x0
  __int64 v6; // x0
  const char *v7; // x0
  _BYTE v8[32]; // [xsp+8h] [xbp-118h] BYREF
  __int16 v9; // [xsp+28h] [xbp-F8h]
  _QWORD v10[8]; // [xsp+50h] [xbp-D0h] BYREF
  __int128 v11; // [xsp+90h] [xbp-90h]
  __int128 v12; // [xsp+A0h] [xbp-80h]
  __int128 v13; // [xsp+B0h] [xbp-70h]
  __int128 v14; // [xsp+C0h] [xbp-60h]
  __int128 v15; // [xsp+D0h] [xbp-50h]
  __int128 v16; // [xsp+E0h] [xbp-40h]

  if ( !a1 )
    return 4294967294LL;
  if ( !*(_QWORD *)(a1 + 528) )
    return 4294967294LL;
  if ( *(_QWORD *)(a1 + 656) )
    return 0;
  v10[4] = 0;
  v10[7] = 0;
  v15 = 0u;
  v16 = 0u;
  v13 = 0u;
  v14 = 0u;
  v11 = 0u;
  v12 = 0u;
  v10[0] = sub_100448DB4;
  v10[1] = sub_100448DBC;
  v10[2] = sub_100448E28;
  v10[3] = sub_100448E30;
  v10[5] = sub_100448E6C;
  v10[6] = sub_100448F78;
  v3 = (_QWORD *)(a1 + 656);
  *(_QWORD *)&v12 = sub_100448FB0;
  *(_QWORD *)&v13 = sub_100448FE0;
  *(_QWORD *)&v16 = sub_100449010;
  v4 = nghttp3_settings_default_versioned(4, v8);
  v9 = 257;
  v5 = nghttp3_mem_default(v4);
  v6 = nghttp3_conn_client_new_versioned(a1 + 656, 4, v10, 4, v8, v5, a1);
  if ( (_DWORD)v6 )
  {
    if ( *(_BYTE *)(a1 + 128) == 1 )
    {
      if ( *(_QWORD *)(a1 + 136) )
      {
        v7 = (const char *)nghttp3_strerror(v6);
        masque_log_write(a1, 0, "masque h3: nghttp3 client init failed: %s", v7);
      }
    }
    return 4294967290LL;
  }
  result = sub_100449074(a1, a1 + 664);
  if ( (_DWORD)result )
    return result;
  if ( (unsigned int)nghttp3_conn_bind_control_stream(*v3, *(_QWORD *)(a1 + 664)) )
    return 4294967290LL;
  result = sub_100449074(a1, a1 + 672);
  if ( !(_DWORD)result )
  {
    result = sub_100449074(a1, a1 + 680);
    if ( !(_DWORD)result )
    {
      if ( (unsigned int)nghttp3_conn_bind_qpack_streams(*v3, *(_QWORD *)(a1 + 672), *(_QWORD *)(a1 + 680)) )
        return 4294967290LL;
      else
        return 0;
    }
  }
  return result;
}
