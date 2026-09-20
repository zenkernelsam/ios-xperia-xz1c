// _wa_sudoku_httpmask_join_path @ 0x1004bb008
__int64 __fastcall wa_sudoku_httpmask_join_path(
        __int64 a1,
        const char *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int128 a9,
        __int128 a10,
        __int128 a11,
        __int128 a12)
{
  const char *v13; // x20
  int v14; // w21
  __int64 result; // x0
  size_t v16; // x8
  __int64 v17; // x9
  size_t v18; // x0
  __int128 v19; // [xsp+0h] [xbp-60h] BYREF
  __int128 v20; // [xsp+10h] [xbp-50h]
  __int128 v21; // [xsp+20h] [xbp-40h] BYREF
  __int128 v22; // [xsp+30h] [xbp-30h]

  v21 = 0u;
  v22 = 0u;
  v19 = 0u;
  v20 = 0u;
  v13 = "/";
  if ( a2 && *a2 )
    v13 = a2;
  if ( a3 )
  {
    v14 = *(unsigned __int8 *)v13;
    result = wa_sudoku_httpmask_normalize_path_root(
               a1,
               (__int64)&v21,
               a3,
               a4,
               a5,
               a6,
               a7,
               a8,
               v19,
               v20,
               v21,
               *((_BYTE **)&v21 + 1));
    if ( !(_DWORD)result )
      return result;
    v16 = strlen(v13);
    if ( v14 == 47 )
      v17 = v21;
    else
      v17 = v21 + 1;
    if ( (unsigned int)sudoku_buf_alloc(&v19, v17 + v16)
      && (!(_QWORD)v21 || sudoku_buf_cat(&v19, v22, v21))
      && (v14 == 47 || sudoku_buf_cat(&v19, "/", 1)) )
    {
      v18 = strlen(v13);
      if ( sudoku_buf_cat(&v19, v13, v18) )
      {
        sudoku_buf_free(&v21);
        return sub_1004BAF88(a3, &v19);
      }
    }
    sudoku_buf_free(&v19);
    sudoku_buf_free(&v21);
  }
  return 0;
}
