// _auth_aes128_sha1_client_udp_post_decrypt @ 0x10049d948
__int64 __fastcall auth_aes128_sha1_client_udp_post_decrypt(__int64 a1, _QWORD *a2, int a3)
{
  __int64 v5; // x20
  unsigned int v6; // w21
  _DWORD v7[5]; // [xsp+4h] [xbp-3Ch] BYREF

  if ( a3 < 5 )
    return 0;
  v5 = *a2;
  v6 = a3 - 4;
  (*(void (__fastcall **)(_DWORD *, _QWORD, _QWORD, _QWORD, _QWORD))(*(_QWORD *)(a1 + 72) + 56LL))(
    v7,
    *a2,
    (unsigned int)(a3 - 4),
    *(_QWORD *)(a1 + 40),
    *(unsigned __int16 *)(a1 + 58));
  if ( v7[0] == *(_DWORD *)(v5 + (unsigned int)a3 - 4) )
    return v6;
  else
    return 0;
}
