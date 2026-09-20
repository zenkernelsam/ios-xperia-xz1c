// -[DLWDoqSocket sendCloseFrame] @ 0x1001cc5b4 size=0xa4
void __cdecl -[DLWDoqSocket sendCloseFrame](DLWDoqSocket *self, SEL a2)
{
  __int64 path; // x20
  ngtcp2_conn *conn; // x21
  __int64 v5; // x0
  __int64 v6; // x0
  __int128 v7; // [xsp+0h] [xbp-50h] BYREF
  __int128 v8; // [xsp+10h] [xbp-40h]
  __int64 v9; // [xsp+20h] [xbp-30h]

  path = ngtcp2_conn_get_path(self->conn);
  v9 = 0;
  v7 = 0u;
  v8 = 0u;
  LODWORD(v7) = 1;
  conn = self->conn;
  v5 = ngtcp2_system_timestamp(path);
  v6 = ngtcp2_conn_write_connection_close_versioned(conn, path, 1, 0, self->wbuf, 1200, &v7, v5);
  if ( v6 >= 1 )
    -[DLWDoqSocket sendBytes:length:ecn:](self, "sendBytes:length:ecn:", self->wbuf, v6, 0, v7, v8, v9);
}