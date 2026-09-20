// _derp_build_client_info @ 0x10039b534
unsigned __int64 __fastcall derp_build_client_info(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        __int128 *a4,
        __int64 a5,
        __int64 a6)
{
  char *v12; // x25
  __int64 i; // x27
  int v14; // w0
  unsigned __int64 v15; // x24
  unsigned __int64 v16; // x19
  __int128 v17; // q0
  __int128 v19; // [xsp+2Fh] [xbp-1B1h] BYREF
  __int64 v20; // [xsp+3Fh] [xbp-1A1h]
  char __str[65]; // [xsp+47h] [xbp-199h] BYREF
  char v22[256]; // [xsp+88h] [xbp-158h] BYREF

  if ( *(_BYTE *)(a6 + 1) == 1 )
  {
    v12 = __str;
    for ( i = 2; i != 34; ++i )
    {
      snprintf(v12, 3u, "%02x", *(unsigned __int8 *)(a6 + i));
      v12 += 2;
    }
    v14 = snprintf(v22, 0x100u, "{\"Version\":%d,\"MeshKey\":\"%s\",\"CanAckPings\":%s,\"IsProber\":%s}");
  }
  else
  {
    v14 = snprintf(v22, 0x100u, "{\"Version\":%d,\"CanAckPings\":%s,\"IsProber\":%s}");
  }
  if ( (unsigned int)(v14 - 256) < 0xFFFFFF01 )
    return 0;
  v15 = v14;
  sub_1002E7330(&v19, 24);
  sub_10039B72C(__str, a3, a5);
  if ( (unsigned int)(v15 + 77) > a2 )
    return 0;
  *(_WORD *)a1 = 2;
  *(_BYTE *)(a1 + 2) = 0;
  *(_BYTE *)(a1 + 3) = (unsigned __int16)(v15 + 72) >> 8;
  *(_BYTE *)(a1 + 4) = v15 + 72;
  v17 = *a4;
  *(_OWORD *)(a1 + 21) = a4[1];
  *(_OWORD *)(a1 + 5) = v17;
  *(_OWORD *)(a1 + 37) = v19;
  *(_QWORD *)(a1 + 53) = v20;
  wireguard_xsalsa20poly1305_encrypt(a1 + 61, v22, v15, (__int64)&v19, (__int64)__str);
  v16 = v15 + 77;
  sub_1002DC078(__str, 32);
  return v16;
}
