// _control_ts2021_client_build_upgrade_request @ 0x10039a508
__int64 __fastcall control_ts2021_client_build_upgrade_request(__int64 a1, const char *a2, char *a3, size_t a4)
{
  __int64 v4; // x23
  int v9; // w0
  __int16 v10; // kr00_2
  __int128 v11; // q1
  __int128 v12; // q1
  __int128 v13; // q1
  unsigned int v14; // w0
  __int64 v15; // x8
  const char *v16; // x9
  __int128 v17; // q1
  _OWORD *v18; // x8
  __int128 v19; // q1
  __int128 v20; // q1
  char __str[64]; // [xsp+1Fh] [xbp-251h] BYREF
  _BYTE v23[32]; // [xsp+5Fh] [xbp-211h] BYREF
  _OWORD v24[2]; // [xsp+7Fh] [xbp-1F1h] BYREF
  _OWORD v25[2]; // [xsp+9Fh] [xbp-1D1h] BYREF
  __int64 v26; // [xsp+C0h] [xbp-1B0h] BYREF
  int v27; // [xsp+C8h] [xbp-1A8h]
  _BYTE v28[2]; // [xsp+1C3h] [xbp-ADh] BYREF
  __int16 v29; // [xsp+1C5h] [xbp-ABh]
  char v30; // [xsp+1C7h] [xbp-A9h]
  __int128 v31; // [xsp+1C8h] [xbp-A8h]
  __int128 v32; // [xsp+1D8h] [xbp-98h]
  _BYTE v33[48]; // [xsp+1E8h] [xbp-88h] BYREF
  _BYTE v34[16]; // [xsp+218h] [xbp-58h] BYREF

  v4 = 0;
  if ( a1 && a2 && a3 )
  {
    if ( *(_DWORD *)a1 == 3 )
      return 0;
    sub_1003996A4(v24);
    v9 = snprintf(__str, 0x40u, "%s%u", "Tailscale Control Protocol v", *(unsigned __int16 *)(a1 + 4));
    sub_10039974C(v25, __str, v9 & (unsigned int)~(v9 >> 31));
    sub_10039974C(v25, a1 + 6, 32);
    v10 = *(_WORD *)(a1 + 4);
    v28[0] = HIBYTE(v10);
    v28[1] = v10;
    v29 = 1;
    v30 = 96;
    v11 = *(_OWORD *)(a1 + 262576);
    v31 = *(_OWORD *)(a1 + 262560);
    v32 = v11;
    sub_10039974C(v25, a1 + 262560, 32);
    if ( (sub_1003997F4(v24, a1 + 262528, a1 + 6, v23) & 1) != 0 )
    {
      v27 = 0;
      v26 = 0;
      sub_10039B118(v33, a1 + 262496, 32, v25, 32, &v26, v23);
      sub_10039974C(v25, v33, 48);
      if ( (sub_1003997F4(v24, a1 + 262464, a1 + 6, v23) & 1) != 0 )
      {
        v27 = 0;
        v26 = 0;
        sub_10039B118(v34, 0, 0, v25, 32, &v26, v23);
        sub_10039974C(v25, v34, 16);
        v12 = v25[1];
        *(_OWORD *)(a1 + 38) = v25[0];
        *(_OWORD *)(a1 + 54) = v12;
        v13 = v24[1];
        *(_OWORD *)(a1 + 70) = v24[0];
        *(_OWORD *)(a1 + 86) = v13;
        sub_1003998C8(v28, 101, &v26);
        v14 = snprintf(
                a3,
                a4,
                "POST /ts2021 HTTP/1.1\r\n"
                "Host: %s\r\n"
                "Upgrade: tailscale-control-protocol\r\n"
                "Connection: Upgrade\r\n"
                "X-Tailscale-Handshake: %s\r\n"
                "\r\n",
                a2,
                (const char *)&v26);
        if ( (v14 & 0x80000000) == 0 )
        {
          v4 = v14;
          if ( v14 < a4 )
          {
            sub_1002DC078(v23, 32);
            sub_1002DC078(v24, 65);
            return v4;
          }
        }
        sub_1002DC078(v23, 32);
        sub_1002DC078(v24, 65);
        return 0;
      }
      sub_1002DC078(v23, 32);
      v4 = 0;
      *(_DWORD *)a1 = 3;
      v15 = a1 + 0x40000;
      v16 = "failed computing handshake ss";
    }
    else
    {
      v4 = 0;
      *(_DWORD *)a1 = 3;
      v15 = a1 + 0x40000;
      v16 = "failed computing handshake es";
    }
    v17 = *((_OWORD *)v16 + 5);
    v18 = (_OWORD *)(v15 + 192);
    v18[4] = *((_OWORD *)v16 + 4);
    v18[5] = v17;
    v18[6] = *((_OWORD *)v16 + 6);
    *(_OWORD *)((char *)v18 + 111) = *(_OWORD *)(v16 + 111);
    v19 = *((_OWORD *)v16 + 1);
    *v18 = *(_OWORD *)v16;
    v18[1] = v19;
    v20 = *((_OWORD *)v16 + 3);
    v18[2] = *((_OWORD *)v16 + 2);
    v18[3] = v20;
    *(_BYTE *)(a1 + 262463) = 0;
  }
  return v4;
}
