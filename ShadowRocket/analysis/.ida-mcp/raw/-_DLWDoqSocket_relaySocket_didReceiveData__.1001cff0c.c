// -[DLWDoqSocket relaySocket:didReceiveData:] @ 0x1001cff0c size=0xd4
void __cdecl -[DLWDoqSocket relaySocket:didReceiveData:](DLWDoqSocket *self, SEL a2, id a3, id a4)
{
  ngtcp2_conn *conn; // x20
  id v6; // x21
  __int64 path; // x20
  ngtcp2_conn *v8; // x22
  void *v9; // x23
  void *v10; // x24
  __int64 v11; // x0
  __int64 v12; // x0
  __int64 v13; // [xsp+8h] [xbp-38h] BYREF

  self->flags |= 8u;
  conn = self->conn;
  if ( conn )
  {
    v13 = 0;
    v6 = objc_retain(a4);
    path = ngtcp2_conn_get_path(conn);
    v8 = self->conn;
    v9 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
    v10 = objc_msgSend(v6, "length");
    objc_release(v6);
    v12 = ngtcp2_system_timestamp(v11);
    -[DLWDoqSocket didReadWithCode:](
      self,
      "didReadWithCode:",
      ngtcp2_conn_read_pkt_versioned(v8, path, 1, &v13, v9, v10, v12));
    -[DLWDoqSocket maybeDequeueWrite](self, "maybeDequeueWrite");
  }
}