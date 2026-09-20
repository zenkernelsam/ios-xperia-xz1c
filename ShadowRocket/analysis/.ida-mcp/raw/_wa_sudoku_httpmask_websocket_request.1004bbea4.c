// _wa_sudoku_httpmask_websocket_request @ 0x1004bbea4
__int64 __fastcall wa_sudoku_httpmask_websocket_request(
        const char *a1,
        __int64 a2,
        const char *a3,
        const char *a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  __int64 v7; // x26
  unsigned int v10; // w9
  __int64 v16; // x8
  unsigned int v17; // w9
  __int64 v18; // x8
  __int64 v19; // x7
  size_t v20; // x23
  size_t v21; // x24
  size_t v22; // x0
  size_t v23; // x0
  size_t v24; // x0
  size_t v25; // x0
  __int128 v27; // [xsp+0h] [xbp-80h] BYREF
  __int128 v28; // [xsp+10h] [xbp-70h]
  __int128 v29; // [xsp+20h] [xbp-60h] BYREF
  __int128 v30; // [xsp+30h] [xbp-50h]
  __int128 v31; // [xsp+40h] [xbp-40h]

  v7 = 0;
  v29 = 0u;
  v30 = 0u;
  v27 = 0u;
  v28 = 0u;
  if ( a1 && a7 )
  {
    v10 = *(unsigned __int8 *)a1;
    if ( *a1 )
    {
      v16 = 1;
      while ( 1 )
      {
        v7 = 0;
        if ( v10 < 0x20 || v10 == 127 )
          break;
        v10 = (unsigned __int8)a1[v16++];
        if ( !v10 )
        {
          if ( !a4 )
            goto LABEL_39;
          v17 = *(unsigned __int8 *)a4;
          if ( !*a4 )
            goto LABEL_39;
          v18 = 1;
          while ( 1 )
          {
            v7 = 0;
            if ( v17 < 0x20 || v17 == 127 )
              goto LABEL_40;
            v17 = (unsigned __int8)a4[v18++];
            if ( !v17 )
            {
              if ( (unsigned int)sub_1004BB2A4(a3) && (a5 || !a6) )
              {
                if ( (unsigned int)wa_sudoku_httpmask_build_path(
                                     a2,
                                     (__int64)"/ws",
                                     a3,
                                     0,
                                     a5,
                                     a6,
                                     (__int64)&v29,
                                     v19,
                                     v27,
                                     SDWORD2(v27),
                                     SHIDWORD(v27),
                                     v28,
                                     v29,
                                     v30,
                                     v31) )
                {
                  v20 = strlen(a1);
                  v21 = strlen(a4);
                  v22 = a3 ? strlen(a3) : 0LL;
                  if ( (unsigned int)sudoku_buf_alloc(&v27, v29 + v20 + v21 + v22 + 554) )
                  {
                    if ( sudoku_buf_cat(&v27, "GET ", 4) )
                    {
                      if ( sudoku_buf_cat(&v27, v30, v29) )
                      {
                        if ( sudoku_buf_cat(&v27, " HTTP/1.1\r\nHost: ", 17) )
                        {
                          v23 = strlen(a1);
                          if ( sudoku_buf_cat(&v27, a1, v23) )
                          {
                            if ( sudoku_buf_cat(&v27, "\r\n", 2) )
                            {
                              if ( sudoku_buf_cat(
                                     &v27,
                                     "User-Agent: Mozilla/5.0 (Macintosh; Intel Mac OS X 14_2_1) AppleWebKit/605.1.15 (KH"
                                     "TML, like Gecko) Version/17.2 Safari/605.1.15\r\n"
                                     "Accept: */*\r\n"
                                     "Accept-Language: en-US,en;q=0.9\r\n"
                                     "Accept-Encoding: gzip, deflate, br\r\n"
                                     "Cache-Control: no-cache\r\n"
                                     "Pragma: no-cache\r\n"
                                     "X-Sudoku-Tunnel: ws\r\n"
                                     "X-Sudoku-Version: 1\r\n",
                                     297) )
                              {
                                if ( sudoku_buf_cat(
                                       &v27,
                                       "Connection: Upgrade\r\n"
                                       "Upgrade: websocket\r\n"
                                       "Sec-WebSocket-Version: 13\r\n"
                                       "Sec-WebSocket-Key: ",
                                       87) )
                                {
                                  v24 = strlen(a4);
                                  if ( sudoku_buf_cat(&v27, a4, v24) )
                                  {
                                    if ( sudoku_buf_cat(&v27, "\r\n", 2) )
                                    {
                                      if ( !a3
                                        || !*a3
                                        || sudoku_buf_cat(&v27, "Authorization: Bearer ", 22)
                                        && (v25 = strlen(a3), sudoku_buf_cat(&v27, a3, v25))
                                        && sudoku_buf_cat(&v27, "\r\n", 2) )
                                      {
                                        v7 = 0;
                                        if ( sudoku_buf_cat(&v27, "\r\n", 2) && (unsigned __int64)v27 <= 0x4000 )
                                          v7 = sub_1004BAF88(a7, &v27);
                                        goto LABEL_40;
                                      }
                                    }
                                  }
                                }
                              }
                            }
                          }
                        }
                      }
                    }
                  }
                }
              }
              goto LABEL_39;
            }
          }
        }
      }
    }
    else
    {
LABEL_39:
      v7 = 0;
    }
  }
LABEL_40:
  sudoku_buf_free(&v27);
  sudoku_buf_free(&v29);
  return v7;
}
