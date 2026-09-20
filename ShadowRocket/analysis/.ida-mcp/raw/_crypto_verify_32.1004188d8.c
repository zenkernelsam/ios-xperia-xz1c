// _crypto_verify_32 @ 0x1004188d8
__int64 __fastcall crypto_verify_32(__int64 a1, __int64 a2)
{
  __int64 v2; // x8
  unsigned __int16 v4; // [xsp+Eh] [xbp-12h]

  v2 = 0;
  v4 = 0;
  do
  {
    v4 |= (unsigned __int8)(*(_BYTE *)(a2 + v2) ^ *(_BYTE *)(a1 + v2));
    ++v2;
  }
  while ( v2 != 32 );
  return ((((unsigned int)v4 - 1) >> 8) & 1) - 1;
}
