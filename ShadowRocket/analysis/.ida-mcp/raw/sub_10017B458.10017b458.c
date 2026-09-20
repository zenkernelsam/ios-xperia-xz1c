// sub_10017B458 @ 0x10017b458
__int64 __fastcall sub_10017B458(__int64 a1, _QWORD *a2)
{
  unsigned __int8 *v4; // x23
  char *v5; // x0
  char *v6; // x21
  __int64 v7; // x0
  __int64 v8; // x22
  __int64 v9; // x0
  __int64 v10; // x22
  _BYTE *v11; // x0
  _BYTE v13[65]; // [xsp+7h] [xbp-79h] BYREF

  v4 = *(unsigned __int8 **)(a1 + 16);
  if ( v4[114] )
  {
    v5 = (char *)calloc(1u, 0x88u);
    v6 = v5;
    if ( *(_BYTE *)(a1 + 25) )
    {
      v7 = sodium_bin2hex((__int64)v13, 0x41u, v4 + 32, 0x20u);
      v8 = sub_1003852E0(v7);
      v9 = sub_1002C4104();
      sub_1002AC288(v8, v9, 0, v13, 64, 1, v6 + 104, 0);
      v10 = 0;
      *(_OWORD *)(v6 + 72) = *(_OWORD *)(v6 + 104);
      *(_OWORD *)(v6 + 88) = *(_OWORD *)(v6 + 120);
    }
    else
    {
      crypto_kx_keypair((__int64)(v5 + 8), (__int64)(v5 + 40));
      v10 = crypto_kx_client_session_keys(
              (__int64)(v6 + 72),
              (__int64)(v6 + 104),
              (__int64)(v6 + 8),
              (__int64)(v6 + 40),
              (__int64)(v4 + 32));
    }
    *(_DWORD *)v6 = 2;
    *(_QWORD *)a1 = v6;
    *a2 = v6;
  }
  else
  {
    if ( v4[115] && *(_BYTE *)(a1 + 25) )
      memcpy(a2 + 4, (const void *)(a1 + 32), *(unsigned __int8 *)(a1 + 27));
    v10 = 0;
  }
  if ( v4[117] )
  {
    v11 = calloc(1u, 0x18u);
    v11[1] = 1;
    *a2 = v11;
  }
  return v10;
}
