// _wa_sudoku_httpmask_websocket_read_frame @ 0x1004bcfe0
__int64 __fastcall wa_sudoku_httpmask_websocket_read_frame(
        __int64 a1,
        __int64 a2,
        _BYTE *a3,
        _DWORD *a4,
        __int64 a5,
        _QWORD *a6)
{
  __int64 v6; // x21
  __int64 v11; // x0
  unsigned __int64 v12; // x8
  __int64 v13; // x9
  char v14; // w11
  int v16; // [xsp+Ch] [xbp-84h] BYREF
  __int64 v17; // [xsp+10h] [xbp-80h] BYREF
  __int64 v18; // [xsp+18h] [xbp-78h] BYREF
  void *v19; // [xsp+20h] [xbp-70h] BYREF
  __int64 v20; // [xsp+28h] [xbp-68h] BYREF
  __int128 v21; // [xsp+30h] [xbp-60h] BYREF
  __int128 v22; // [xsp+40h] [xbp-50h]
  __int128 v23; // [xsp+50h] [xbp-40h] BYREF

  v22 = 0u;
  v23 = 0u;
  v21 = 0u;
  v19 = 0;
  v17 = 0;
  v16 = 0;
  v6 = 0xFFFFFFFFLL;
  if ( a3 && a4 && a5 && a6 )
  {
    *a3 = 0;
    *a4 = 0;
    *a6 = 0;
    v11 = wa_sudoku_httpmask_websocket_read_frame_view(a1, a2, &v21);
    if ( (int)v11 >= 1 )
    {
      *a3 = v21;
      *a4 = DWORD1(v21);
      if ( *((_QWORD *)&v22 + 1) )
      {
        if ( (unsigned int)sub_1004BD16C(a5)
          && (unsigned int)sub_1004BD1D0(v22, *((_QWORD *)&v22 + 1), a5, &v20, &v19, &v17, &v16)
          && (unsigned int)sudoku_buf_replace_space(a5, *((_QWORD *)&v22 + 1), &v18) )
        {
          if ( v16 )
            v20 = *(_QWORD *)(a5 + 16) + v17;
          if ( *((_QWORD *)&v22 + 1) )
          {
            v12 = 0;
            v13 = v20;
            do
            {
              v14 = BYTE8(v21);
              if ( DWORD2(v21) )
                v14 = *((_BYTE *)&v23 + (v12 & 3) + 8);
              *(_BYTE *)(v18 + v12) = v14 ^ *(_BYTE *)(v13 + v12);
              ++v12;
            }
            while ( v12 < *((_QWORD *)&v22 + 1) );
          }
          free(v19);
          goto LABEL_21;
        }
        free(v19);
      }
      else if ( (unsigned int)sub_1004BC790(a5) )
      {
LABEL_21:
        *a6 = v23;
        v6 = 1;
      }
      sodium_memzero((char *)&v23 + 8, 4u);
      return v6;
    }
    return v11;
  }
  return v6;
}
