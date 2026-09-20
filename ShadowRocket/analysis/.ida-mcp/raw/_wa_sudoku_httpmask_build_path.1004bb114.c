// _wa_sudoku_httpmask_build_path @ 0x1004bb114
__int64 __fastcall wa_sudoku_httpmask_build_path(
        __int64 a1,
        const char *a2,
        const char *a3,
        const char *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        int a10,
        int a11,
        __int128 a12,
        __int128 a13,
        __int128 a14,
        __int128 a15)
{
  __int64 result; // x0
  __int64 v23; // x3
  __int64 v24; // x4
  __int64 v25; // x5
  __int64 v26; // x6
  __int64 v27; // x7
  const char *v28; // x22
  size_t v29; // x4
  const char *v30; // x21
  size_t v31; // x4
  __int128 v32; // [xsp+0h] [xbp-90h] BYREF
  __int128 v33; // [xsp+10h] [xbp-80h] BYREF
  __int128 v34; // [xsp+20h] [xbp-70h]
  __int128 v35[2]; // [xsp+30h] [xbp-60h] BYREF

  memset(v35, 0, sizeof(v35));
  v33 = 0u;
  v34 = 0u;
  HIDWORD(v32) = 0;
  if ( !a7 || !a5 && a6 )
    return 0;
  result = sub_1004BB2A4(a3);
  if ( (_DWORD)result )
  {
    result = sub_1004BB2A4(a4);
    if ( (_DWORD)result )
    {
      result = wa_sudoku_httpmask_join_path(a1, a2, (__int64)v35, v23, v24, v25, v26, v27, v32, v33, v34, v35[0]);
      if ( (_DWORD)result )
      {
        if ( !a6
          || (unsigned int)sub_1004BB5AC(
                             a5,
                             a6,
                             "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_",
                             0,
                             &v33) )
        {
          if ( a3 )
            v28 = a3;
          else
            v28 = "";
          if ( a3 )
            v29 = strlen(a3);
          else
            v29 = 0;
          if ( (unsigned int)sub_1004BB2FC(v35, (char *)&v32 + 12, "auth", v28, v29)
            && (unsigned int)sub_1004BB2FC(v35, (char *)&v32 + 12, "ed", v34, v33) )
          {
            v30 = a4 ? a4 : "";
            v31 = a4 ? strlen(a4) : 0LL;
            if ( (unsigned int)sub_1004BB2FC(v35, (char *)&v32 + 12, "token", v30, v31) )
            {
              sudoku_buf_free(&v33);
              return sub_1004BAF88(a7, v35);
            }
          }
          sudoku_buf_free(&v33);
        }
        sudoku_buf_free(v35);
        return 0;
      }
    }
  }
  return result;
}
