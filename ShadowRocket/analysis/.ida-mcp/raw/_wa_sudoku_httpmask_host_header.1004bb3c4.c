// _wa_sudoku_httpmask_host_header @ 0x1004bb3c4
__int64 __fastcall wa_sudoku_httpmask_host_header(char *__s, int a2, int a3, __int64 a4)
{
  __int64 result; // x0
  char v7; // w24
  __int64 v10; // x8
  int v11; // w9
  size_t v12; // x22
  int v13; // w8
  bool v14; // w23
  _BOOL4 v15; // w8
  _BOOL4 v16; // w9
  bool v17; // zf
  bool v18; // w24
  __int64 v19; // x8
  int v20; // w23
  __int64 v21; // x9
  const char *v22; // x1
  __int64 v23; // x2
  unsigned int v24; // w0
  _OWORD v25[2]; // [xsp+10h] [xbp-70h] BYREF
  char __str[8]; // [xsp+30h] [xbp-50h] BYREF

  result = 0;
  memset(v25, 0, sizeof(v25));
  if ( __s && a4 )
  {
    v7 = *__s;
    if ( *__s )
    {
      v10 = 1;
      LOBYTE(v11) = *__s;
      do
      {
        result = 0;
        if ( (unsigned __int8)v11 < 0x20u || (unsigned __int8)v11 == 127 )
          return result;
        v11 = (unsigned __int8)__s[v10++];
      }
      while ( v11 );
      v12 = strlen(__s);
      if ( a3 )
        v13 = 443;
      else
        v13 = 80;
      v14 = v13 != a2;
      v15 = strchr(__s, 58) != 0;
      v16 = v7 != 91;
      v18 = v15 && v16;
      v17 = !v15 || !v16;
      v19 = 2;
      if ( v17 )
        v19 = 0;
      v20 = a2 != 0 && v14;
      v21 = 8;
      if ( !v20 )
        v21 = 0;
      if ( (unsigned int)sudoku_buf_alloc(v25, v12 + v21 + v19) )
      {
        if ( !v18 )
        {
          v22 = __s;
          v23 = v12;
          goto LABEL_22;
        }
        if ( sudoku_buf_cat(v25, "[", 1) && sudoku_buf_cat(v25, __s, v12) )
        {
          v22 = "]";
          v23 = 1;
LABEL_22:
          if ( sudoku_buf_cat(v25, v22, v23) )
          {
            if ( (v20 & 1) == 0 )
              return sub_1004BAF88(a4, v25);
            v24 = snprintf(__str, 8u, ":%u", a2);
            if ( v24 - 8 >= 0xFFFFFFF9 )
            {
              if ( sudoku_buf_cat(v25, __str, v24) )
                return sub_1004BAF88(a4, v25);
            }
          }
        }
      }
      sudoku_buf_free(v25);
    }
    return 0;
  }
  return result;
}
