// _wa_sudoku_httpmask_header_value @ 0x1004bc4b4
__int64 __fastcall wa_sudoku_httpmask_header_value(
        unsigned __int8 *a1,
        unsigned __int64 a2,
        _BYTE *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        int a9,
        int a10,
        unsigned __int64 a11)
{
  __int64 result; // x0
  unsigned __int64 v15; // x23
  unsigned __int64 v16; // x24
  unsigned __int64 v17; // x22
  __int64 v18; // x25
  unsigned __int64 v19; // x8
  __int64 v20; // x9
  unsigned __int64 v21; // x26
  unsigned __int64 v22; // x8
  int v23; // w9
  int v25; // w10
  int v27; // w0
  int v28; // [xsp+4h] [xbp-4Ch] BYREF
  unsigned __int64 v29; // [xsp+8h] [xbp-48h] BYREF

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 && a4 && *a3 )
  {
    if ( (unsigned int)wa_sudoku_httpmask_response_header_read(a1, a2, &v28, &v29) == 1 )
    {
      v15 = v29;
      v16 = v29 - 1;
      if ( v29 < 2 )
      {
        v17 = 0;
      }
      else
      {
        v17 = 0;
        while ( a1[v17] != 13 || a1[v17 + 1] != 10 )
        {
          if ( v16 == ++v17 )
          {
            v17 = v29 - 1;
            break;
          }
        }
      }
      v18 = v29 - 3;
      do
      {
        if ( v17 + 3 >= v15 || (v19 = v17 + 2, a1[v17 + 2] == 13) && a1[v17 + 3] == 10 )
        {
          if ( (unsigned int)sub_1004BC790(a4) )
            return 0;
          else
            return 0xFFFFFFFFLL;
        }
        while ( a1[v17 + 2] != 13 || a1[v17 + 3] != 10 )
        {
          if ( v18 == ++v17 )
          {
            v17 = v16;
            goto LABEL_22;
          }
        }
        v17 += 2LL;
LABEL_22:
        if ( v19 >= v17 )
          return 0xFFFFFFFFLL;
        v20 = 0;
        v21 = v19;
        while ( a1[v21] != 58 )
        {
          ++v21;
          --v20;
          if ( v17 == v21 )
            return 0xFFFFFFFFLL;
        }
        result = 0xFFFFFFFFLL;
        if ( !v20 || v17 == v21 )
          return result;
      }
      while ( !(unsigned int)sub_1004BC6C4(&a1[v19], -v20, a3) );
      v22 = v21 + 1;
      if ( v21 + 1 < v17 )
      {
        while ( 1 )
        {
          v23 = a1[v22];
          if ( v23 != 32 && v23 != 9 )
            break;
          if ( v17 == ++v22 )
          {
            v22 = v17;
            break;
          }
        }
      }
      if ( v17 > v22 )
      {
        while ( 1 )
        {
          v25 = a1[v17 - 1];
          if ( v25 != 32 && v25 != 9 )
            break;
          if ( --v17 <= v22 )
            goto LABEL_52;
        }
      }
      if ( v17 == v22 )
LABEL_52:
        v27 = sub_1004BC790(a4);
      else
        v27 = sudoku_buf_assign(a4, &a1[v22], v17 - v22);
      if ( v27 )
        return 1;
      else
        return 0xFFFFFFFFLL;
    }
    else
    {
      return 0xFFFFFFFFLL;
    }
  }
  return result;
}
