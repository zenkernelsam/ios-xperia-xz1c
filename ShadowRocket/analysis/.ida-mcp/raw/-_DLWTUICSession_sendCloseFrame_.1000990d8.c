// -[DLWTUICSession sendCloseFrame] @ 0x1000990d8 size=0xac
void __cdecl -[DLWTUICSession sendCloseFrame](DLWTUICSession *self, SEL a2)
{
  __int64 path; // x21
  ngtcp2_conn *conn; // x22
  __int64 v5; // x0
  __int64 v6; // x0
  _QWORD v7[2]; // [xsp+0h] [xbp-60h] BYREF
  _DWORD v8[8]; // [xsp+10h] [xbp-50h] BYREF
  __int64 v9; // [xsp+30h] [xbp-30h]

  path = ngtcp2_conn_get_path(self->conn);
  v9 = 0;
  memset(v8, 0, sizeof(v8));
  v8[0] = 1;
  conn = self->conn;
  v5 = ngtcp2_system_timestamp(path);
  v6 = ngtcp2_conn_write_connection_close_versioned(conn, path, 1, 0, self->buf, 1200, v8, v5);
  if ( v6 >= 1 )
  {
    v7[0] = self->buf;
    v7[1] = v6;
    -[DLWTUICSession writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v7, 1, 0);
  }
}