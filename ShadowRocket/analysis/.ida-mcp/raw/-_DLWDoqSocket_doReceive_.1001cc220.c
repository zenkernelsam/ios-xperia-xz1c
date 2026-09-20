// -[DLWDoqSocket doReceive] @ 0x1001cc220 size=0x17c
void __cdecl -[DLWDoqSocket doReceive](DLWDoqSocket *self, SEL a2)
{
  size_t v3; // x20
  char *v4; // x21
  __int64 path; // x22
  ssize_t v6; // x0
  unsigned __int64 v7; // x24
  ngtcp2_conn *conn; // x23
  __int64 v9; // x0
  __int64 v10; // x23
  int *v11; // x0
  NSString *v12; // x20
  __int64 v13; // [xsp+8h] [xbp-48h] BYREF

  v13 = 0;
  v3 = -[DLWDoqSocket bytesAvailable](self, "bytesAvailable");
  -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->readBuffer, "ensureCapacityForWrite:", v3);
  v4 = -[GCDAsyncSocketPreBuffer writeBuffer](self->readBuffer, "writeBuffer");
  path = ngtcp2_conn_get_path(self->conn);
  while ( 1 )
  {
    v6 = recv(self->socketFD, v4, v3, 0);
    v7 = v6;
    if ( v6 < 1 )
      break;
    conn = self->conn;
    v9 = ngtcp2_system_timestamp(v6);
    v10 = ngtcp2_conn_read_pkt_versioned(conn, path, 1, &v13, v4, v7, v9);
    if ( -[DLWDoqSocket bytesAvailable](self, "bytesAvailable") <= v7 )
      goto LABEL_9;
    v3 -= v7;
    -[DLWDoqSocket setBytesAvailable:](
      self,
      "setBytesAvailable:",
      (char *)-[DLWDoqSocket bytesAvailable](self, "bytesAvailable") - v7);
    if ( (_DWORD)v10 )
      goto LABEL_10;
  }
  if ( !v6 || *__error() == 35 )
  {
    v10 = 0;
LABEL_9:
    -[DLWDoqSocket setBytesAvailable:](self, "setBytesAvailable:", 0);
LABEL_10:
    -[DLWDoqSocket didReadWithCode:](self, "didReadWithCode:", v10);
    return;
  }
  v11 = __error();
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("recv error => %s"),
            strerror(*v11)));
  -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", v12);
  objc_release(v12);
}