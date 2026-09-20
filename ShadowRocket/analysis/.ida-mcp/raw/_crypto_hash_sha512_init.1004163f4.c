// _crypto_hash_sha512_init @ 0x1004163f4
__int64 __fastcall crypto_hash_sha512_init(__int64 a1)
{
  *(_QWORD *)(a1 + 64) = 0;
  *(_QWORD *)(a1 + 72) = 0;
  *(_OWORD *)a1 = xmmword_100663108;
  *(_OWORD *)(a1 + 16) = xmmword_100663118;
  *(_OWORD *)(a1 + 32) = xmmword_100663128;
  *(_OWORD *)(a1 + 48) = xmmword_100663138;
  return 0;
}
