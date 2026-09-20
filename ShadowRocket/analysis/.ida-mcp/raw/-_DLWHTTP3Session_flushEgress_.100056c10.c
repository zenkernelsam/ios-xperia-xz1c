// -[DLWHTTP3Session flushEgress] @ 0x100056c10 size=0x2f8
void __cdecl -[DLWHTTP3Session flushEgress](DLWHTTP3Session *self, SEL a2)
{
  ngtcp2_conn *conn; // x0
  unsigned __int64 max_tx_udp_payload_size; // x20
  unsigned __int64 v5; // x8
  __int64 v6; // x21
  _BOOL4 v7; // w27
  __int64 v8; // x22
  unsigned __int64 length; // x22
  unsigned __int64 offset; // x23
  __int64 max_data_left; // x0
  bool v12; // w25
  __int64 v13; // x0
  __int64 v14; // x7
  bool v15; // zf
  int v16; // w8
  __int64 v17; // x0
  __int64 v18; // x23
  unsigned __int64 v19; // [xsp+20h] [xbp-120h]
  __int64 v20; // [xsp+28h] [xbp-118h]
  _QWORD v21[2]; // [xsp+30h] [xbp-110h] BYREF
  int v22; // [xsp+44h] [xbp-FCh] BYREF
  __int64 v23; // [xsp+48h] [xbp-F8h] BYREF
  __int64 v24; // [xsp+50h] [xbp-F0h] BYREF
  __int64 v25; // [xsp+58h] [xbp-E8h] BYREF
  _BYTE v26[128]; // [xsp+60h] [xbp-E0h] BYREF

  v25 = -1;
  v23 = 0;
  conn = self->conn;
  if ( conn )
  {
    max_tx_udp_payload_size = ngtcp2_conn_get_max_tx_udp_payload_size(conn, a2);
    v5 = ngtcp2_conn_get_send_quantum(self->conn) / max_tx_udp_payload_size;
    if ( v5 >= 0x20 )
      v5 = 32;
    if ( v5 <= 1 )
      v5 = 1;
    v19 = v5;
    v6 = ngtcp2_system_timestamp();
    v7 = 0;
    v8 = 0;
    while ( 1 )
    {
      v20 = v8;
      while ( 1 )
      {
        offset = self->ack.offset;
        length = self->ack.length;
        if ( self->h3conn )
        {
          max_data_left = ngtcp2_conn_get_max_data_left(self->conn);
          v12 = max_data_left != 0;
          v22 = 0;
          v25 = -1;
          if ( v7 || max_data_left == 0 )
          {
            v13 = 0;
            v14 = 0;
          }
          else
          {
            v13 = nghttp3_conn_writev_stream(self->h3conn, &v25, &v22, v26, 8);
            if ( v13 < 0 )
            {
              -[DLWHTTPSession closeWithReason:](
                self,
                "closeWithReason:",
                CFSTR("nghttp3_conn_writev_stream returned error: %s"),
                nghttp3_strerror());
              return;
            }
            v14 = v22 ? 3LL : 1LL;
          }
        }
        else
        {
          v12 = 0;
          v13 = 0;
          v14 = 0;
          v22 = 0;
          v25 = -1;
        }
        if ( v13 )
          v15 = 1;
        else
          v15 = length == offset;
        v16 = v15;
        if ( ((v7 | v16) & 1) == 0 )
          goto LABEL_38;
        v17 = ngtcp2_conn_writev_stream_versioned(
                self->conn,
                0,
                1,
                &v23,
                self->buf,
                max_tx_udp_payload_size,
                &v24,
                v14,
                v25,
                v26,
                v13,
                v6);
        if ( !v17 )
          goto LABEL_38;
        v18 = v17;
        if ( v25 != -1 && (v24 & 0x8000000000000000LL) == 0 )
        {
          self->ack.length += v24;
          if ( (unsigned int)nghttp3_conn_add_write_offset(self->h3conn) )
          {
            -[DLWHTTPSession closeWithReason:](
              self,
              "closeWithReason:",
              CFSTR("nghttp3_conn_add_write_offset returned error: %s"),
              nghttp3_strerror());
            return;
          }
        }
        v7 = v18 < 1;
        if ( v18 >= 1 )
          break;
        if ( !v12 )
          goto LABEL_39;
        if ( v18 != -230 )
        {
          if ( v18 == -219 )
          {
            nghttp3_conn_shutdown_stream_write(self->h3conn, v25);
          }
          else
          {
            if ( v18 != -208 )
            {
LABEL_39:
              -[DLWHTTPSession closeWithReason:](
                self,
                "closeWithReason:",
                CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
                ngtcp2_strerror(v18));
              return;
            }
            nghttp3_conn_block_stream(self->h3conn, v25);
            self->flags |= 0x100u;
          }
        }
      }
      v21[0] = self->buf;
      v21[1] = v18;
      if ( !-[DLWHTTP3Session writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v21, 1, (unsigned __int8)v23) )
        break;
      v8 = v20 + 1;
      if ( v20 + 1 == v19 || !ngtcp2_conn_get_cwnd_left(self->conn) )
      {
LABEL_38:
        ngtcp2_conn_update_pkt_tx_time(self->conn, v6);
        -[DLWHTTP3Session updateFlushTimer](self, "updateFlushTimer");
        return;
      }
    }
    ngtcp2_conn_update_pkt_tx_time(self->conn, v6);
    -[DLWHTTP3Session handleSocketError](self, "handleSocketError");
  }
}