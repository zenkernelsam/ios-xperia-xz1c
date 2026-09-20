// _wa_sudoku_httpmask_normalize_path_root @ 0x1004bae58
__int64 __fastcall wa_sudoku_httpmask_normalize_path_root(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int128 a9,
        __int128 a10,
        __int64 a11,
        _BYTE *a12)
{
  _BYTE *v13; // x20
  __int64 v14; // x21
  unsigned __int8 *v15; // x8
  int v16; // t1
  __int64 v18; // x8
  char v19; // w9
  int v21; // w9
  _OWORD v22[2]; // [xsp+0h] [xbp-50h] BYREF
  __int64 v23; // [xsp+20h] [xbp-30h] BYREF
  _BYTE *v24; // [xsp+28h] [xbp-28h] BYREF

  memset(v22, 0, sizeof(v22));
  if ( a2 )
  {
    sub_1004BAD74(a1, &v24, &v23);
    if ( !v23 )
      return sub_1004BAF88(a2, v22);
    v13 = v24;
    v14 = v23;
    while ( *v13 == 47 )
    {
      ++v13;
      if ( !--v14 )
        return sub_1004BAF88(a2, v22);
    }
    v15 = &v24[v23 - 1];
    while ( 1 )
    {
      v16 = *v15--;
      if ( v16 != 47 )
        break;
      if ( !--v14 )
        return sub_1004BAF88(a2, v22);
    }
    v18 = 0;
    while ( 1 )
    {
      v19 = v13[v18];
      if ( (unsigned __int8)(v19 - 48) >= 0xAu && (unsigned __int8)((v19 & 0xDF) - 65) >= 0x1Au )
      {
        v21 = (unsigned __int8)v13[v18];
        if ( v21 != 95 && v21 != 45 )
          break;
      }
      if ( v14 == ++v18 )
      {
        if ( !(unsigned int)sudoku_buf_alloc(v22, v14 + 1)
          || !sudoku_buf_cat(v22, "/", 1)
          || !sudoku_buf_cat(v22, v13, v14) )
        {
          sudoku_buf_free(v22);
          return 0;
        }
        return sub_1004BAF88(a2, v22);
      }
    }
  }
  return 0;
}
