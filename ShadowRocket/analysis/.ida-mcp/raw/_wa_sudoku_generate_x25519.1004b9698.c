// _wa_sudoku_generate_x25519 @ 0x1004b9698
__int64 __fastcall wa_sudoku_generate_x25519(void *a1, __int64 a2)
{
  __int64 result; // x0
  int v5; // w8

  result = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      v5 = pthread_once(&stru_100801018, (void (*)(void))sub_1004BAB94);
      result = 0;
      if ( !v5 && (dword_100801028 & 0x80000000) == 0 )
      {
        arc4random_buf(a1, 0x20u);
        if ( (unsigned int)crypto_scalarmult_base(a2, (__int64)a1) )
        {
          sodium_memzero((__int64)a1, 0x20u);
          return 0;
        }
        else
        {
          return 1;
        }
      }
    }
  }
  return result;
}
