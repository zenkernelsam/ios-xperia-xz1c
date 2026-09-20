// _wa_sudoku_record_init @ 0x1004b9ccc
__int64 __fastcall wa_sudoku_record_init(
        __int64 a1,
        _OWORD *a2,
        _OWORD *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        int a9,
        int a10,
        __int64 a11)
{
  __int64 result; // x0
  int v15; // w8
  __int128 v16; // q1
  __int128 v17; // q1
  int __buf; // [xsp+4h] [xbp-2Ch] BYREF
  __int64 v19; // [xsp+8h] [xbp-28h] BYREF

  result = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      if ( a3 )
      {
        v15 = pthread_once(&stru_100801018, (void (*)(void))sub_1004BAB94);
        result = 0;
        if ( !v15 && (dword_100801028 & 0x80000000) == 0 )
        {
          sub_1004B9DBC(a1);
          *(_QWORD *)(a1 + 112) = 0;
          *(_OWORD *)(a1 + 80) = 0u;
          *(_OWORD *)(a1 + 96) = 0u;
          *(_OWORD *)(a1 + 48) = 0u;
          *(_OWORD *)(a1 + 64) = 0u;
          *(_OWORD *)(a1 + 16) = 0u;
          *(_OWORD *)(a1 + 32) = 0u;
          *(_OWORD *)a1 = 0u;
          v16 = a2[1];
          *(_OWORD *)a1 = *a2;
          *(_OWORD *)(a1 + 16) = v16;
          v17 = a3[1];
          *(_OWORD *)(a1 + 32) = *a3;
          *(_OWORD *)(a1 + 48) = v17;
          *(_BYTE *)(a1 + 109) = 0;
          __buf = 0;
          do
            arc4random_buf(&__buf, 4u);
          while ( (unsigned int)(__buf + 1) < 2 );
          *(_DWORD *)(a1 + 64) = __buf;
          v19 = 0;
          do
            arc4random_buf(&v19, 8u);
          while ( (unsigned __int64)(v19 + 1) < 2 );
          *(_QWORD *)(a1 + 72) = v19;
          return 1;
        }
      }
    }
  }
  return result;
}
