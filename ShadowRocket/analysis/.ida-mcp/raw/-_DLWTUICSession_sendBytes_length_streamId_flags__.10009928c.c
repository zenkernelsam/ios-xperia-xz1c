// -[DLWTUICSession sendBytes:length:streamId:flags:] @ 0x10009928c size=0x7c
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[DLWTUICSession sendBytes:length:streamId:flags:](
        DLWTUICSession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4,
        signed __int64 a5,
        unsigned int a6)
{
  __int64 v6; // x19
  __int64 v11; // x24
  signed __int64 v12; // x19

  v6 = *(_QWORD *)&a6;
  v11 = ngtcp2_system_timestamp(self);
  v12 = -[DLWTUICSession sendBytes:length:streamId:flags:timestamp:](
          self,
          "sendBytes:length:streamId:flags:timestamp:",
          a3,
          a4,
          a5,
          v6,
          v11);
  ngtcp2_conn_update_pkt_tx_time(self->conn, v11);
  return v12;
}