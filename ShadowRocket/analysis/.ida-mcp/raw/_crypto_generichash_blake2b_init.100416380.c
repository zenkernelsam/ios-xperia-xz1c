// _crypto_generichash_blake2b_init @ 0x100416380
__int64 __fastcall crypto_generichash_blake2b_init(
        __int64 a1,
        __int64 a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  __int64 v9; // x9

  v9 = 0xFFFFFFFFLL;
  if ( a3 <= 0x40 && (unsigned __int64)(a4 - 65) >= 0xFFFFFFFFFFFFFFC0LL )
  {
    if ( a2 && a3 )
    {
      if ( !(unsigned int)blake2b_init_key(a1, (unsigned __int8)a4, a2, (unsigned __int8)a3) )
        return 0;
    }
    else if ( !(unsigned int)blake2b_init(a1, (unsigned __int8)a4) )
    {
      return 0;
    }
    return 0xFFFFFFFFLL;
  }
  return v9;
}
