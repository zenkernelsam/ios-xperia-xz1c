// _crypto_generichash_blake2b @ 0x100416348
__int64 __fastcall crypto_generichash_blake2b(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        unsigned __int64 a6)
{
  if ( (unsigned __int64)(a2 - 65) < 0xFFFFFFFFFFFFFFC0LL || a6 > 0x40 )
    return 0xFFFFFFFFLL;
  else
    return blake2b(a1, a3, a5, (unsigned __int8)a2, a4, (unsigned __int8)a6);
}
