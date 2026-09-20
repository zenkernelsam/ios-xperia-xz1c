// -[DLWHysteriaSession sendBytes:length:streamId:flags:] @ 0x1001a085c size=0x90
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[DLWHysteriaSession sendBytes:length:streamId:flags:](
        DLWHysteriaSession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        signed __int64 a5,
        unsigned int a6)
{
  __int64 v6; // x21
  __int64 v11; // x19
  signed __int64 v12; // x21
  ngtcp2_conn *conn; // x0

  v6 = *(_QWORD *)&a6;
  v11 = ngtcp2_system_timestamp(self);
  v12 = -[DLWHysteriaSession sendBytes:length:streamId:flags:timestamp:](
          self,
          "sendBytes:length:streamId:flags:timestamp:",
          a3,
          a4,
          a5,
          v6,
          v11);
  conn = self->conn;
  if ( conn && !self->pendingDatagram )
    ngtcp2_conn_update_pkt_tx_time(conn, v11);
  return v12;
}