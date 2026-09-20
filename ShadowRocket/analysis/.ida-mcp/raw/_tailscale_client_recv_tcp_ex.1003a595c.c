// _tailscale_client_recv_tcp_ex @ 0x1003a595c
__int64 __fastcall tailscale_client_recv_tcp_ex(__int64 a1, __int64 a2, __int64 __src, unsigned __int64 a4, _BYTE *a5)
{
  __int64 v5; // x22
  unsigned int *v7; // x25
  __int64 v8; // x9
  _BYTE *v11; // x24
  _BYTE *i; // x10
  int v14; // w9
  const char *send_data; // x0
  char *v16; // x21
  void (__fastcall *v17)(__int64, _QWORD, __int64, char *, size_t); // x25
  size_t v18; // x0
  int v19; // w10
  __int64 v20; // x27
  __int64 v21; // x10
  __int64 v22; // x11
  int *v23; // x23
  int v24; // w28
  __int64 v25; // x0
  unsigned int v26; // w8
  unsigned __int64 v27; // x25
  unsigned __int64 v28; // x27
  __int64 v29; // x23
  void (__fastcall *v30)(__int64, _QWORD, __int64, _BYTE *); // x8
  char v31; // [xsp+Fh] [xbp-100D1h] BYREF
  __int64 v32; // [xsp+10h] [xbp-100D0h] BYREF
  char __str[96]; // [xsp+1Bh] [xbp-100C5h] BYREF
  _BYTE v34[65541]; // [xsp+7Bh] [xbp-10065h] BYREF

  v5 = 4294967294LL;
  if ( !a1 )
    return v5;
  if ( !__src )
    return v5;
  if ( !a4 )
    return v5;
  v7 = (unsigned int *)(a1 + 535560);
  v8 = *(unsigned int *)(a1 + 535888);
  if ( (int)v8 < 1 )
    return v5;
  v11 = (_BYTE *)(a1 + 542870);
  for ( i = (_BYTE *)(a1 + 535706); *i != 1 || *(_DWORD *)(i - 10) != (_DWORD)a2; i += 12 )
  {
    if ( !--v8 )
      return 4294967294LL;
  }
  if ( a5 )
    *a5 = 1;
  v14 = *(_DWORD *)(i - 6);
  if ( v14 != 1 )
  {
    if ( !v14 )
    {
      v5 = sub_1003A5C9C(a1, __src, a4);
      if ( (v5 & 0x80000000) == 0 )
      {
        send_data = (const char *)control_get_send_data(*(_QWORD *)(a1 + 8));
        if ( send_data )
        {
          v16 = (char *)send_data;
          v17 = *(void (__fastcall **)(__int64, _QWORD, __int64, char *, size_t))(a1 + 543152);
          if ( v17 )
          {
            v18 = strlen(send_data);
            v17(a1, *(_QWORD *)(a1 + 543232), a2, v16, v18);
          }
          free(v16);
        }
      }
      return v5;
    }
    return 4294967294LL;
  }
  v19 = *(_DWORD *)(a1 + 527760);
  if ( v19 < 1 )
    return 4294967294LL;
  v20 = 0;
  v21 = 65968LL * (unsigned int)v19;
  v22 = a1 + 65976;
  v5 = 4294967294LL;
  while ( *(_BYTE *)(v22 + v20 + 7) != 1 || *(_DWORD *)(v22 + v20) != (_DWORD)a2 )
  {
    v20 += 65968;
    if ( v21 == v20 )
      return v5;
  }
  v23 = (int *)(a1 + v20 + 16);
  v24 = *v23;
  v32 = 0;
  v31 = 0;
  v25 = derp_client_recv_data((__int64)v23, __src, a4, (__int64)v34, 65541, &v32, &v31);
  if ( (v25 & 0x80000000) != 0 )
  {
    v5 = 4294967292LL;
    sub_1003A5CE4(a1, 4294967292LL, "DERP parse error");
  }
  else
  {
    v5 = v25;
    if ( *v23 == 4 )
    {
      magicsock_set_derp_status(*(_QWORD *)a1, *(unsigned __int16 *)(a1 + v20 + 65980), 2);
      *(_BYTE *)(a1 + v20 + 65982) = 0;
      *(_QWORD *)(a1 + v20 + 65968) = 0;
    }
    if ( v24 != 4 && *v23 == 4 )
    {
      if ( *v11 == 1 )
      {
        snprintf(__str, 0x60u, "DERP region %u connected", *(unsigned __int16 *)(a1 + v20 + 65980));
        if ( *v11 == 1 )
          sub_1003A48D8(a1, 2, __str);
      }
      v26 = *v7;
      if ( (int)*v7 >= 1 )
      {
        v27 = 0;
        if ( v26 >= 0x40 )
          v28 = 64;
        else
          v28 = v26;
        v29 = a1 + 527880;
        do
        {
          if ( *(_BYTE *)v29 == 1 && *(_QWORD *)(v29 + 8) )
            sub_1003A5D8C(a1, v29, 1);
          ++v27;
          v29 += 120;
        }
        while ( v27 < v28 );
      }
    }
    if ( v32 )
    {
      v30 = *(void (__fastcall **)(__int64, _QWORD, __int64, _BYTE *))(a1 + 543152);
      if ( v30 )
        v30(a1, *(_QWORD *)(a1 + 543232), a2, v34);
    }
    if ( a5 )
      *a5 = v31;
  }
  return v5;
}
