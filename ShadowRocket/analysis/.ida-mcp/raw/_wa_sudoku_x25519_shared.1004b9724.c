// _wa_sudoku_x25519_shared @ 0x1004b9724
__int64 __fastcall wa_sudoku_x25519_shared(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  int v7; // w8

  result = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      if ( a3 )
      {
        v7 = pthread_once(&stru_100801018, (void (*)(void))sub_1004BAB94);
        result = 0;
        if ( !v7 && (dword_100801028 & 0x80000000) == 0 )
        {
          if ( (unsigned int)crypto_scalarmult(a3, a1, a2) )
          {
            sodium_memzero(a3, 0x20u);
            return 0;
          }
          else
          {
            return 1;
          }
        }
      }
    }
  }
  return result;
}
