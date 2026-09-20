// _wa_sudoku_httpmask_websocket_key @ 0x1004bbcf4
__int64 __fastcall wa_sudoku_httpmask_websocket_key(__int64 a1)
{
  __int64 v1; // x19
  _BYTE __buf[16]; // [xsp+8h] [xbp-28h] BYREF

  v1 = a1;
  if ( a1 )
  {
    arc4random_buf(__buf, 0x10u);
    v1 = sub_1004BB5AC(__buf, 16, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/", 1, v1);
    sodium_memzero(__buf, 0x10u);
  }
  return v1;
}
