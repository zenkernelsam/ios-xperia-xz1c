// _wa_sudoku_httpmask_websocket_response_validate @ 0x1004bc7e8
__int64 __fastcall wa_sudoku_httpmask_websocket_response_validate(
        unsigned __int8 *a1,
        unsigned __int64 a2,
        char *a3,
        __int64 a4)
{
  __int64 v7; // x22
  __int64 v8; // x22
  __int64 v9; // x4
  __int64 v10; // x5
  __int64 v11; // x6
  __int64 v12; // x7
  __int64 v13; // x4
  __int64 v14; // x5
  __int64 v15; // x6
  __int64 v16; // x7
  int v18; // w0
  int v19; // [xsp+0h] [xbp-90h]
  int v20; // [xsp+0h] [xbp-90h]
  int v21; // [xsp+4h] [xbp-8Ch] BYREF
  unsigned __int64 v22; // [xsp+8h] [xbp-88h] BYREF
  __int128 v23; // [xsp+10h] [xbp-80h] BYREF
  __int128 v24; // [xsp+20h] [xbp-70h]
  __int128 v25; // [xsp+30h] [xbp-60h] BYREF
  __int128 __s2; // [xsp+40h] [xbp-50h]
  __int128 v27; // [xsp+50h] [xbp-40h] BYREF
  __int128 v28; // [xsp+60h] [xbp-30h]

  v27 = 0u;
  v28 = 0u;
  v25 = 0u;
  __s2 = 0u;
  v23 = 0u;
  v24 = 0u;
  if ( !a3 )
    goto LABEL_10;
  v7 = 0;
  if ( (unsigned int)wa_sudoku_httpmask_response_header_read(a1, a2, &v21, &v22) == 1 && v21 == 101 )
  {
    v8 = v22;
    if ( !(unsigned int)sub_1004BC964(a1, v22, "Upgrade", "websocket")
      || !(unsigned int)sub_1004BC964(a1, v8, "Connection", "Upgrade")
      || (unsigned int)wa_sudoku_httpmask_header_value(
                         (__int64)a1,
                         v8,
                         "Sec-WebSocket-Accept",
                         (__int64)&v27,
                         v9,
                         v10,
                         v11,
                         v12,
                         v19,
                         v21,
                         v22) != 1
      || !(unsigned int)wa_sudoku_httpmask_websocket_accept(a3, (__int64)&v25)
      || (_QWORD)v27 != (_QWORD)v25
      || memcmp((const void *)v28, (const void *)__s2, v27) )
    {
      goto LABEL_10;
    }
    if ( !a4 )
      goto LABEL_19;
    v18 = wa_sudoku_httpmask_header_value(
            (__int64)a1,
            v22,
            "X-Sudoku-Early",
            (__int64)&v23,
            v13,
            v14,
            v15,
            v16,
            v20,
            v21,
            v22);
    if ( (v18 & 0x80000000) == 0 )
    {
      if ( v18 )
      {
        if ( v18 == 1 && !(unsigned int)sub_1004BB6F0(v24, v23, 1, a4) )
          goto LABEL_10;
LABEL_19:
        v7 = 1;
        goto LABEL_11;
      }
      if ( (unsigned int)sub_1004BC790(a4) )
        goto LABEL_19;
    }
LABEL_10:
    v7 = 0;
  }
LABEL_11:
  sudoku_buf_free(&v23);
  sudoku_buf_free(&v25);
  sudoku_buf_free(&v27);
  return v7;
}
