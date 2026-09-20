// _wa_sudoku_httpmask_response_header_read @ 0x1004bc17c
__int64 __fastcall wa_sudoku_httpmask_response_header_read(
        unsigned __int8 *a1,
        unsigned __int64 a2,
        _DWORD *a3,
        unsigned __int64 *a4)
{
  __int64 v4; // x8
  unsigned __int64 v5; // x8
  unsigned __int64 v6; // x9
  unsigned __int64 v7; // x9
  unsigned __int8 *v8; // x10
  bool v10; // zf
  bool v11; // zf
  int v12; // w9
  int v13; // w10
  int v14; // w11
  int v15; // w12
  __int64 v16; // x14
  unsigned __int64 v17; // x12
  unsigned __int64 v18; // x13
  unsigned __int8 *v19; // x15
  int v20; // w16
  unsigned __int64 v21; // x16
  unsigned __int64 v22; // x14
  unsigned __int8 *v23; // x15
  unsigned __int64 v24; // x1
  unsigned __int64 v25; // x15
  unsigned __int64 v26; // x4
  unsigned __int64 v27; // x1
  __int64 v28; // x5
  int v29; // w8
  bool v31; // zf
  unsigned int v32; // w5
  bool v34; // w4

  v4 = 0xFFFFFFFFLL;
  if ( a1 && a3 && a4 )
  {
    *a3 = 0;
    *a4 = 0;
    if ( a2 < 4 )
    {
LABEL_13:
      if ( a2 >> 14 )
        return 0xFFFFFFFFLL;
      else
        return 0;
    }
    else
    {
      v5 = 0;
      v6 = 0x4000;
      if ( a2 < 0x4000 )
        v6 = a2;
      v7 = v6 - 3;
      v8 = a1 + 1;
      while ( a1[v5] != 13 || v8[v5] != 10 || v8[v5 + 1] != 13 || v8[v5 + 2] != 10 )
      {
        if ( v7 == ++v5 )
          goto LABEL_13;
      }
      if ( v5 >= 0xC
        && (*(_QWORD *)a1 == 0x302E312F50545448LL ? (v10 = a1[8] == 32) : (v10 = 0),
            v10 || (*(_QWORD *)a1 == 0x312E312F50545448LL ? (v11 = a1[8] == 32) : (v11 = 0), v11))
        && (v12 = a1[9], (unsigned int)(v12 - 58) >= 0xFFFFFFF7)
        && (v13 = a1[10], (unsigned int)(v13 - 58) >= 0xFFFFFFF6)
        && (v14 = a1[11], (unsigned int)(v14 - 58) >= 0xFFFFFFF6)
        && ((v15 = a1[12], v15 == 32) || v15 == 13) )
      {
        v16 = 0;
        v17 = v5 + 4;
        v18 = v5 + 3;
        v19 = a1;
        do
        {
          v20 = *v19;
          if ( v20 == 10 )
          {
            if ( !v16 || *(v19 - 1) != 13 )
              return 0xFFFFFFFFLL;
          }
          else if ( v20 == 13 )
          {
            if ( v5 + v16 == -3 || v19[1] != 10 )
              return 0xFFFFFFFFLL;
          }
          else if ( !*v19 )
          {
            return 0xFFFFFFFFLL;
          }
          v21 = v5 + v16--;
          ++v19;
        }
        while ( v21 != -3 );
        v22 = 0;
        v23 = a1 + 1;
        while ( *(v23 - 1) != 13 || *v23 != 10 )
        {
          ++v23;
          if ( v18 == ++v22 )
          {
            v22 = v5 + 3;
            break;
          }
        }
        v24 = v22 + 3;
        if ( v22 + 3 < v17 )
        {
          v25 = v5 + 1;
          do
          {
            v26 = v22 + 2;
            if ( a1[v22 + 2] == 13 && a1[v24] == 10 )
              break;
            v27 = v22 + 3;
            if ( v22 + 3 >= v17 )
              return 0xFFFFFFFFLL;
            while ( a1[v22 + 2] != 13 || a1[v22 + 3] != 10 )
            {
              if ( v25 == ++v22 )
              {
                v22 = v18;
                goto LABEL_58;
              }
            }
            v22 += 2LL;
LABEL_58:
            if ( v26 >= v22 )
              return 0xFFFFFFFFLL;
            v28 = 0;
            while ( 1 )
            {
              v29 = a1[v26];
              if ( v29 == 58 )
                break;
              if ( (unsigned int)(v29 - 48) >= 0xA && (v29 & 0xFFFFFFDF) - 65 >= 0x1A )
              {
                v31 = (unsigned int)(v29 - 33) > 0x3F
                   || ((1LL << ((unsigned __int8)v29 - 33)) & 0xE00000000000367DLL) == 0;
                if ( v31 && v29 != 126 && v29 != 124 )
                  return 0xFFFFFFFFLL;
              }
              ++v26;
              --v28;
              ++v27;
              v4 = 0xFFFFFFFFLL;
              if ( v22 == v26 )
                return v4;
            }
            v4 = 0xFFFFFFFFLL;
            if ( !v28 || v22 == v26 )
              return v4;
            while ( v27 < v22 )
            {
              v32 = a1[v27];
              v34 = v32 < 0x20 && v32 != 9;
              v4 = 0xFFFFFFFFLL;
              if ( v32 != 127 )
              {
                ++v27;
                if ( !v34 )
                  continue;
              }
              return v4;
            }
            v24 = v22 + 3;
          }
          while ( v22 + 3 < v17 );
        }
        *a3 = 10 * v13 + 100 * v12 + v14 - 5328;
        *a4 = v17;
        return 1;
      }
      else
      {
        return 0xFFFFFFFFLL;
      }
    }
  }
  return v4;
}
