// _wa_sudoku_record_rekey @ 0x1004b9e38
__int64 __fastcall wa_sudoku_record_rekey(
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
  int v16; // w22
  _QWORD *v17; // x23
  __int64 v18; // x23
  __int128 v19; // q1
  __int128 v20; // q1
  int __buf; // [xsp+4h] [xbp-3Ch] BYREF
  __int64 v22; // [xsp+8h] [xbp-38h] BYREF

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
          if ( *(unsigned __int8 *)(a1 + 109) <= 2u )
            v16 = *(unsigned __int8 *)(a1 + 109);
          else
            v16 = 0;
          if ( v16 != 2
            || (v17 = *(_QWORD **)(a1 + 112)) == 0
            || (unsigned int)sub_100266090(*v17)
            && (unsigned int)sub_100266090(v17[1])
            && (unsigned int)sub_1004BABB0(*v17)
            && (unsigned int)sub_1004BAC0C(v17[1]) )
          {
            v18 = *(_QWORD *)(a1 + 112);
            sodium_memzero(a1, 0x78u);
            *(_QWORD *)(a1 + 112) = v18;
            v19 = a2[1];
            *(_OWORD *)a1 = *a2;
            *(_OWORD *)(a1 + 16) = v19;
            v20 = a3[1];
            *(_OWORD *)(a1 + 32) = *a3;
            *(_OWORD *)(a1 + 48) = v20;
            *(_BYTE *)(a1 + 109) = v16;
            __buf = 0;
            do
              arc4random_buf(&__buf, 4u);
            while ( (unsigned int)(__buf + 1) < 2 );
            *(_DWORD *)(a1 + 64) = __buf;
            v22 = 0;
            do
              arc4random_buf(&v22, 8u);
            while ( (unsigned __int64)(v22 + 1) < 2 );
            *(_QWORD *)(a1 + 72) = v22;
            return 1;
          }
          else
          {
            sub_1004B9DBC(a1);
            return 0;
          }
        }
      }
    }
  }
  return result;
}
