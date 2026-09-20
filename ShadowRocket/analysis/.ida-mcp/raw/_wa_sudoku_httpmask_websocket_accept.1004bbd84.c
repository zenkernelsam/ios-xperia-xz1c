// _wa_sudoku_httpmask_websocket_accept @ 0x1004bbd84
__int64 __fastcall wa_sudoku_httpmask_websocket_accept(char *__s, __int64 a2)
{
  __int64 v3; // x21
  size_t v5; // x0
  size_t v6; // x0
  CC_LONG len[4]; // [xsp+0h] [xbp-60h] BYREF
  __int128 data; // [xsp+10h] [xbp-50h]
  unsigned __int8 md[8]; // [xsp+20h] [xbp-40h] BYREF
  __int64 v11; // [xsp+28h] [xbp-38h]
  int v12; // [xsp+30h] [xbp-30h]

  *(_OWORD *)len = 0u;
  data = 0u;
  *(_QWORD *)md = 0;
  v11 = 0;
  v12 = 0;
  if ( !__s )
    goto LABEL_8;
  v3 = 0;
  if ( a2 && *__s )
  {
    v5 = strlen(__s);
    if ( (unsigned int)sudoku_buf_alloc(len, v5 + 36) )
    {
      v6 = strlen(__s);
      if ( sudoku_buf_cat(len, __s, v6) )
      {
        if ( sudoku_buf_cat(len, "258EAFA5-E914-47DA-95CA-C5AB0DC85B11", 36) )
        {
          CC_SHA1((const void *)data, len[0], md);
          v3 = sub_1004BB5AC(md, 20, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/", 1, a2);
          goto LABEL_9;
        }
      }
    }
LABEL_8:
    v3 = 0;
  }
LABEL_9:
  sub_1004B8158(len);
  sodium_memzero(md, 0x14u);
  return v3;
}
