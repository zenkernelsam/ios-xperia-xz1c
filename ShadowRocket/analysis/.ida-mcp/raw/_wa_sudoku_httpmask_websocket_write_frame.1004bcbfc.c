// _wa_sudoku_httpmask_websocket_write_frame @ 0x1004bcbfc
__int64 __fastcall wa_sudoku_httpmask_websocket_write_frame(
        __int64 *a1,
        unsigned int a2,
        int a3,
        __int64 a4,
        unsigned __int64 a5)
{
  __int64 result; // x0
  char v10; // w8
  __int64 v11; // x23
  __int64 v12; // x24
  __int64 v13; // x1
  __int64 v14; // x8
  char v15; // w9
  __int64 v16; // x10
  __int64 v17; // x11
  void *v18; // [xsp+0h] [xbp-60h] BYREF
  __int64 v19; // [xsp+8h] [xbp-58h] BYREF
  int __buf; // [xsp+14h] [xbp-4Ch] BYREF
  _BYTE v21[14]; // [xsp+1Ah] [xbp-46h] BYREF

  result = 0;
  memset(&v21[1], 0, 13);
  __buf = 0;
  v18 = 0;
  if ( a1 && a2 <= 0xF && a5 <= 0x400000 )
  {
    if ( !a4 && a5 || a2 >= 8 && a5 > 0x7D )
      return 0;
    if ( (a2 & 0xE) == 8 || (result = 0, a2 <= 0xA) && ((1 << a2) & 0x407) != 0 )
    {
      v21[0] = a2 | 0x80;
      if ( a5 > 0x7D )
      {
        if ( a5 >> 16 )
        {
          v21[1] = 127;
          *(_DWORD *)&v21[2] = 0;
          v21[6] = 0;
          v21[7] = BYTE2(a5);
          v21[8] = BYTE1(a5);
          v10 = -1;
          v11 = 10;
          v21[9] = a5;
        }
        else
        {
          v21[1] = 126;
          v21[2] = BYTE1(a5);
          v21[3] = a5;
          v10 = -2;
          v11 = 4;
        }
      }
      else
      {
        v21[1] = a5;
        v10 = a5 | 0x80;
        v11 = 2;
      }
      if ( a3 )
      {
        v21[1] = v10;
        arc4random_buf(&__buf, 4u);
        *(_DWORD *)&v21[v11] = __buf;
        v11 += 4;
      }
      v12 = *a1;
      if ( !(unsigned int)sub_1004BA52C(a4, a5, a1, &v19, &v18) || (unsigned int)sudoku_buf_has_error(a1) )
        goto LABEL_20;
      if ( (a1[3] & 1) != 0 || a1[2] || a1[1] || *a1 )
      {
        if ( (unsigned int)sudoku_buf_ensure(a1, v11 + a5) )
          goto LABEL_20;
      }
      else if ( !(unsigned int)sudoku_buf_alloc(a1, v11 + a5) )
      {
        goto LABEL_20;
      }
      if ( sudoku_buf_cat(a1, v21, v11) )
      {
        if ( !a5 )
          goto LABEL_35;
        v13 = v19;
        if ( a3 )
        {
          v14 = 0;
          do
          {
            v15 = *(_BYTE *)((unsigned __int64)&__buf | v14 & 3) ^ *(_BYTE *)(v13 + v14);
            v16 = a1[2];
            v17 = (*a1)++;
            *(_BYTE *)(v16 + v17) = v15;
            ++v14;
          }
          while ( a5 != v14 );
          goto LABEL_35;
        }
        if ( sudoku_buf_cat(a1, v19, a5) )
        {
LABEL_35:
          free(v18);
          sodium_memzero(&__buf, 4u);
          return 1;
        }
        *a1 = v12;
      }
LABEL_20:
      free(v18);
      return 0;
    }
  }
  return result;
}
