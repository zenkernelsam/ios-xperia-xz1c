// _vless_enc_aead_open @ 0x1004c90c0
__int64 __fastcall vless_enc_aead_open(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  __int64 v13; // x21

  if ( !a1 || !*(_DWORD *)(a1 + 588) )
    return 0;
  v13 = a5;
  if ( !a5 )
  {
    v13 = a1 + 576;
    vless_enc_aead_increase_nonce(a1 + 576);
  }
  return sub_100265AC8(a1, a2, a3, a4, v13, 12, a6, a7, a8, a9);
}
