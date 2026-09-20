// _crypto_hash_sha512_final @ 0x100416e80
__int64 crypto_hash_sha512_final(__int64 a1, __int64 a2, __int64 a3, ...)
{
  unsigned int v5; // w8
  _BYTE v7[640]; // [xsp+8h] [xbp-2E8h] BYREF
  _BYTE v8[64]; // [xsp+288h] [xbp-68h] BYREF

  __dmb(9u);
  v5 = (*(_DWORD *)(a1 + 72) >> 3) & 0x7F;
  if ( v5 >= 0x70 )
  {
    memcpy((void *)(a1 + 80 + v5), &unk_1006633C8, 128 - v5);
    sub_10041655C(a1, a1 + 80, v7, v8);
    *(_OWORD *)(a1 + 160) = 0u;
    *(_OWORD *)(a1 + 176) = 0u;
    *(_OWORD *)(a1 + 128) = 0u;
    *(_OWORD *)(a1 + 144) = 0u;
    *(_OWORD *)(a1 + 96) = 0u;
    *(_OWORD *)(a1 + 112) = 0u;
    *(_OWORD *)(a1 + 80) = 0u;
  }
  else
  {
    memcpy((void *)(a1 + v5 + 80), &unk_1006633C8, 112 - v5);
  }
  sub_100416FAC(a1 + 192, a1 + 64, 16);
  sub_10041655C(a1, a1 + 80, v7, v8);
  sub_100416FAC(a2, a1, 64);
  sodium_memzero(v7, 0x2C0u);
  sodium_memzero((void *)a1, 0xD0u);
  return 0;
}
