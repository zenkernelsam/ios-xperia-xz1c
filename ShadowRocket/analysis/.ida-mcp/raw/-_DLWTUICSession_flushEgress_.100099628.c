// -[DLWTUICSession flushEgress] @ 0x100099628 size=0x150
void __cdecl -[DLWTUICSession flushEgress](DLWTUICSession *self, SEL a2)
{
  ngtcp2_conn *conn; // x0
  unsigned __int64 max_tx_udp_payload_size; // x20
  unsigned __int64 send_quantum; // x0
  unsigned __int64 v6; // x8
  unsigned __int64 v7; // x23
  __int64 v8; // x20
  unsigned __int64 v9; // x24
  bool v10; // cf
  __int64 v11; // x0
  NSString *v12; // x20
  _QWORD v13[2]; // [xsp+8h] [xbp-58h] BYREF
  __int64 v14; // [xsp+18h] [xbp-48h] BYREF

  v14 = 0;
  conn = self->conn;
  if ( conn )
  {
    max_tx_udp_payload_size = ngtcp2_conn_get_max_tx_udp_payload_size(conn, a2);
    send_quantum = ngtcp2_conn_get_send_quantum(self->conn);
    v6 = send_quantum / max_tx_udp_payload_size;
    if ( send_quantum / max_tx_udp_payload_size >= 0x20 )
      v6 = 32;
    if ( v6 <= 1 )
      v7 = 1;
    else
      v7 = v6;
    v8 = ngtcp2_system_timestamp(send_quantum);
    v9 = 0;
    while ( 1 )
    {
      if ( self->currentWrite )
        v10 = 1;
      else
        v10 = v9 >= v7;
      if ( v10 )
        goto LABEL_16;
      v11 = ngtcp2_conn_write_pkt_versioned(self->conn, 0, 1, &v14, self->buf, 1200, v8);
      if ( v11 < 1 )
        break;
      v13[0] = self->buf;
      v13[1] = v11;
      ++v9;
      if ( !-[DLWTUICSession writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v13, 1, (unsigned __int8)v14) )
        goto LABEL_16;
    }
    if ( (v11 & 0x8000000000000000LL) == 0 )
    {
LABEL_16:
      ngtcp2_conn_update_pkt_tx_time(self->conn, v8);
      -[DLWTUICSession updateFlushTimer](self, "updateFlushTimer");
      return;
    }
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
              ngtcp2_strerror(v11)));
    -[DLWTUICSession closeWithReason:](self, "closeWithReason:", v12);
    objc_release(v12);
  }
}