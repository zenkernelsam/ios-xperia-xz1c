// _wa_sudoku_obfs_new_with_table @ 0x1004beb4c
_DWORD *__fastcall wa_sudoku_obfs_new_with_table(__int64 a1, __int64 a2, int a3, int a4)
{
  _DWORD *v7; // x0
  _DWORD *v8; // x19
  unsigned __int64 *v9; // x8
  unsigned __int64 v10; // x10
  unsigned __int64 v11; // x9
  char v12; // w11
  __int64 v13; // x9
  __int64 v14; // x8
  __int64 v15; // x10
  unsigned __int64 v16; // x8
  unsigned __int64 v17; // x10
  unsigned __int64 v18; // x9
  unsigned __int64 v19; // x9

  v7 = calloc(1u, 0x38u);
  v8 = v7;
  if ( a1 && v7 )
  {
    v9 = (unsigned __int64 *)(a1 + 20528);
    v10 = *(_QWORD *)(a1 + 20528);
    while ( 1 )
    {
      if ( v10 - 1 > 0xFFFFFFFFFFFFFFFDLL )
        goto LABEL_22;
      v11 = __ldxr(v9);
      if ( v11 != v10 )
        break;
      if ( __stxr(v10 + 1, v9) )
        goto LABEL_9;
      v12 = 1;
LABEL_10:
      v10 = v11;
      if ( (v12 & 1) != 0 )
      {
        *(_QWORD *)v7 = a1;
        v7[2] = 1;
        do
        {
          arc4random_buf(v8 + 10, 8u);
          v13 = *((_QWORD *)v8 + 5);
        }
        while ( !v13 );
        v14 = a3 & (unsigned int)~(a3 >> 31);
        if ( (int)v14 <= a4 )
          LODWORD(v15) = a4;
        else
          LODWORD(v15) = a3 & ~(a3 >> 31);
        if ( (int)v15 >= 100 )
          v15 = 100;
        else
          v15 = (unsigned int)v15;
        v16 = (unsigned __int64)(((unsigned __int64)(v14 << 32) * (unsigned __int128)0xA3D70A3D70A3D70BLL) >> 64) >> 6;
        v17 = ((unsigned __int64)(v15 << 32) * (unsigned __int128)0x28F5C28F5C28F5DuLL) >> 64;
        if ( v17 > v16 )
        {
          v18 = v13 - 0x61C8864680B583EBLL;
          *((_QWORD *)v8 + 5) = v18;
          v19 = 0x94D049BB133111EBLL
              * ((0xBF58476D1CE4E5B9LL * (v18 ^ (v18 >> 30))) ^ ((0xBF58476D1CE4E5B9LL * (v18 ^ (v18 >> 30))) >> 27));
          v16 += (((v19 >> 63) ^ HIDWORD(v19)) * (v17 - v16)) >> 32;
        }
        *((_QWORD *)v8 + 6) = v16;
        return v8;
      }
    }
    __clrex();
LABEL_9:
    v12 = 0;
    goto LABEL_10;
  }
LABEL_22:
  free(v7);
  return 0;
}
