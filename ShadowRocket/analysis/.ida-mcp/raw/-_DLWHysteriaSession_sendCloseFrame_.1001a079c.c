// -[DLWHysteriaSession sendCloseFrame] @ 0x1001a079c size=0xc0
void __cdecl -[DLWHysteriaSession sendCloseFrame](DLWHysteriaSession *self, SEL a2)
{
  __int64 v2; // x29
  __int64 v3; // x30
  __int64 path; // x21
  ngtcp2_conn *conn; // x22
  __int64 v7; // x0
  __int64 v8; // x0
  _QWORD v9[2]; // [xsp+0h] [xbp-70h] BYREF
  _DWORD v10[8]; // [xsp+10h] [xbp-60h] BYREF
  __int64 v11; // [xsp+30h] [xbp-40h]
  __int64 v12; // [xsp+60h] [xbp-10h]
  __int64 v13; // [xsp+68h] [xbp-8h]

  if ( !self->pendingDatagram )
  {
    v12 = v2;
    v13 = v3;
    path = ngtcp2_conn_get_path(self->conn);
    v11 = 0;
    memset(v10, 0, sizeof(v10));
    v10[0] = 1;
    conn = self->conn;
    v7 = ngtcp2_system_timestamp(path);
    v8 = ngtcp2_conn_write_connection_close_versioned(conn, path, 1, 0, self->buf, 1481, v10, v7);
    if ( v8 >= 1 )
    {
      v9[0] = self->buf;
      v9[1] = v8;
      -[DLWHysteriaSession writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v9, 1, 0);
    }
  }
}