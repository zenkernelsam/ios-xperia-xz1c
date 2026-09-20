// _tailscale_client_tick @ 0x1003a6288
void __fastcall tailscale_client_tick(__int64 a1)
{
  _BYTE *v2; // x23
  int *v3; // x26
  uint64_t v4; // x0
  unsigned __int64 v5; // x20
  __int64 v6; // x27
  __int64 v7; // x22
  __int64 v8; // x23
  __int64 v9; // x8
  _DWORD *v10; // x9
  unsigned int v11; // w8
  __int64 v12; // x21
  int *v13; // x20
  __int64 v14; // x0
  __int64 v15; // x0
  __int64 v16; // x1
  __int64 v17; // x0
  const char *send_data; // x0
  char *v19; // x20
  size_t v20; // x0
  _QWORD *v21; // [xsp+8h] [xbp-100C8h]
  void (__fastcall **v22)(__int64, _QWORD, __int64); // [xsp+10h] [xbp-100C0h]
  _BYTE *v23; // [xsp+20h] [xbp-100B0h]
  unsigned int *v24; // [xsp+28h] [xbp-100A8h]
  char __str[65600]; // [xsp+30h] [xbp-100A0h] BYREF

  if ( a1 )
  {
    v2 = (_BYTE *)(a1 + 542870);
    v24 = (unsigned int *)(a1 + 535560);
    v3 = (int *)(a1 + 527760);
    v4 = wireguard_sys_now_ns();
    if ( *v3 >= 1 )
    {
      v5 = v4;
      v6 = 0;
      v22 = (void (__fastcall **)(__int64, _QWORD, __int64))(v2 + 298);
      v21 = v2 + 362;
      v23 = v2;
      while ( 1 )
      {
        v7 = a1 + 16 + 65968 * v6;
        if ( (*(_BYTE *)(v7 + 65967) & 1) == 0 )
        {
          if ( *(_QWORD *)(v7 + 65952) - 1LL < v5 )
            *(_QWORD *)(v7 + 65952) = 0;
          goto LABEL_20;
        }
        if ( *(_DWORD *)v7 != 4 && *(_QWORD *)(v7 + 65952) - 1LL < v5 )
          break;
LABEL_20:
        if ( ++v6 >= *v3 )
          goto LABEL_24;
      }
      v8 = *(unsigned int *)(v7 + 65960);
      *(_BYTE *)(v7 + 65967) = 0;
      *(_DWORD *)(v7 + 65960) = -1;
      magicsock_set_derp_status(*(_QWORD *)a1, *(unsigned __int16 *)(v7 + 65964), 0);
      sub_1003A7A64(a1 + 16 + 65968 * v6);
      v9 = v24[82];
      if ( (int)v9 < 1 )
      {
LABEL_12:
        if ( (v8 & 0x80000000) != 0 )
        {
LABEL_15:
          v2 = v23;
          if ( *v23 == 1 )
          {
            snprintf(__str, 0x80u, "DERP region %u handshake timed out", *(unsigned __int16 *)(v7 + 65964));
            if ( *v23 == 1 )
              sub_1003A48D8(a1, 1, __str);
          }
          goto LABEL_20;
        }
      }
      else
      {
        v10 = v24 + 34;
        while ( *((_BYTE *)v10 + 10) != 1 || *v10 != (_DWORD)v8 )
        {
          v10 += 3;
          if ( !--v9 )
            goto LABEL_12;
        }
        *((_BYTE *)v10 + 10) = 0;
        *v10 = -1;
        if ( (v8 & 0x80000000) != 0 )
          goto LABEL_15;
      }
      if ( *v22 )
        (*v22)(a1, *v21, v8);
      goto LABEL_15;
    }
LABEL_24:
    if ( (v2[1] & 1) == 0 )
      sub_1003A6610(a1, 0);
    magicsock_tick(*(_QWORD *)a1);
    control_tick(*(_QWORD *)(a1 + 8));
    v11 = *v24;
    if ( (int)*v24 < 1 )
    {
      v17 = *((_QWORD *)v3 + 1);
      if ( v17 )
      {
        wireguard_tick(v17, (__int64)__str, 65600);
        sub_1003A6A18(a1);
      }
    }
    else
    {
      if ( v11 >= 0x40 )
        v12 = 64;
      else
        v12 = v11;
      v13 = v3 + 30;
      do
      {
        if ( *(_BYTE *)v13 == 1 )
        {
          v14 = *((_QWORD *)v13 + 1);
          if ( v14 )
          {
            v15 = wireguard_tick(v14, (__int64)__str, 65600);
            sub_1003A6914(a1, v13, v15, v16, __str);
          }
        }
        v13 += 30;
        --v12;
      }
      while ( v12 );
    }
    if ( (v24[33] & 0x80000000) == 0 )
    {
      if ( *(_QWORD *)(v2 + 282) )
      {
        send_data = (const char *)control_get_send_data(*(_QWORD *)(a1 + 8));
        if ( send_data )
        {
          v19 = (char *)send_data;
          v20 = strlen(send_data);
          (*(void (__fastcall **)(__int64, _QWORD, _QWORD, char *, size_t))(v2 + 282))(
            a1,
            *(_QWORD *)(v2 + 362),
            v24[33],
            v19,
            v20);
          free(v19);
        }
      }
    }
    if ( v24[83] == 5 && (v24[33] & 0x80000000) != 0 )
    {
      sub_1003A48D8(a1, 1, "reconnecting control plane...");
      v24[83] = 0;
      tailscale_client_start(a1);
    }
  }
}
