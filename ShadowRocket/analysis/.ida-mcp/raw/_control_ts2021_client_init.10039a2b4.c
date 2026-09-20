// _control_ts2021_client_init @ 0x10039a2b4
__int64 __fastcall control_ts2021_client_init(_DWORD *a1, int a2, __int128 *a3, _OWORD *a4)
{
  __int64 v4; // x21
  int v9; // w0
  __int128 v10; // q0
  __int128 v11; // q1
  __int128 v12; // q1
  __int128 v13; // q0
  __int128 v14; // q0
  __int128 v15; // q0
  __int128 v16; // q0
  _DWORD *v17; // x8
  const char *v18; // x9
  __int128 v19; // q1
  _OWORD *v20; // x8
  __int128 v21; // q1
  __int128 v22; // q1
  _BYTE v24[32]; // [xsp+17h] [xbp-F9h] BYREF
  _OWORD v25[2]; // [xsp+37h] [xbp-D9h] BYREF
  _OWORD v26[2]; // [xsp+57h] [xbp-B9h] BYREF
  char __str[64]; // [xsp+78h] [xbp-98h] BYREF
  __int64 v28; // [xsp+B8h] [xbp-58h] BYREF
  int v29; // [xsp+C0h] [xbp-50h]

  v4 = 0;
  if ( a1 && a3 && a4 )
  {
    bzero(a1, 0x401C0u);
    sub_1003996A4(v25);
    v9 = snprintf(__str, 0x40u, "%s%u", "Tailscale Control Protocol v", a2);
    sub_10039974C(v26, __str, v9 & (unsigned int)~(v9 >> 31));
    sub_10039974C(v26, a3, 32);
    sub_10039974C(v26, a4 + 10, 32);
    if ( (sub_1003997F4(v25, a4 + 8, a3, v24) & 1) != 0 )
    {
      v29 = 0;
      v28 = 0;
      sub_10039B118(a1 + 46, a4 + 2, 32, v26, 32, &v28, v24);
      sub_10039974C(v26, a1 + 46, 48);
      if ( (sub_1003997F4(v25, a4, a3, v24) & 1) != 0 )
      {
        v4 = 1;
        *a1 = 1;
        *((_WORD *)a1 + 2) = a2;
        v10 = *a3;
        *(_OWORD *)((char *)a1 + 22) = a3[1];
        *(_OWORD *)((char *)a1 + 6) = v10;
        v11 = v26[1];
        *(_OWORD *)((char *)a1 + 38) = v26[0];
        *(_OWORD *)((char *)a1 + 54) = v11;
        v12 = v25[1];
        *(_OWORD *)((char *)a1 + 70) = v25[0];
        *(_OWORD *)((char *)a1 + 86) = v12;
        v13 = a4[1];
        *((_OWORD *)a1 + 16404) = *a4;
        *((_OWORD *)a1 + 16405) = v13;
        v14 = a4[3];
        *((_OWORD *)a1 + 16406) = a4[2];
        *((_OWORD *)a1 + 16407) = v14;
        v15 = a4[9];
        *((_OWORD *)a1 + 16408) = a4[8];
        *((_OWORD *)a1 + 16409) = v15;
        v16 = a4[11];
        *((_OWORD *)a1 + 16410) = a4[10];
        *((_OWORD *)a1 + 16411) = v16;
        sub_1002DC078(v24, 32);
        sub_1002DC078(v25, 65);
        return v4;
      }
      sub_1002DC078(v24, 32);
      v4 = 0;
      *a1 = 3;
      v17 = a1 + 0x10000;
      v18 = "failed computing handshake ss";
    }
    else
    {
      v4 = 0;
      *a1 = 3;
      v17 = a1 + 0x10000;
      v18 = "failed computing handshake es";
    }
    v19 = *((_OWORD *)v18 + 5);
    v20 = v17 + 48;
    v20[4] = *((_OWORD *)v18 + 4);
    v20[5] = v19;
    v20[6] = *((_OWORD *)v18 + 6);
    *(_OWORD *)((char *)v20 + 111) = *(_OWORD *)(v18 + 111);
    v21 = *((_OWORD *)v18 + 1);
    *v20 = *(_OWORD *)v18;
    v20[1] = v21;
    v22 = *((_OWORD *)v18 + 3);
    v20[2] = *((_OWORD *)v18 + 2);
    v20[3] = v22;
    *((_BYTE *)a1 + 262463) = 0;
  }
  return v4;
}
