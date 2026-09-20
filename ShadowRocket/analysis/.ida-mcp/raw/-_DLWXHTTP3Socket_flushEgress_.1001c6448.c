// -[DLWXHTTP3Socket flushEgress] @ 0x1001c6448
void __cdecl -[DLWXHTTP3Socket flushEgress](DLWXHTTP3Socket *self, SEL a2)
{
  ngtcp2_conn *conn; // x0
  unsigned __int64 max_tx_udp_payload_size; // x20
  unsigned __int64 send_quantum; // x0
  unsigned __int64 v6; // x8
  __int64 v7; // x21
  _BOOL4 v8; // w27
  __int64 v9; // x22
  unsigned __int64 length; // x22
  unsigned __int64 offset; // x23
  __int64 max_data_left; // x0
  bool v13; // w25
  __int64 v14; // x0
  __int64 v15; // x7
  bool v16; // zf
  int v17; // w8
  __int64 v18; // x0
  __int64 v19; // x23
  __int64 v20; // x0
  unsigned __int64 v21; // [xsp+20h] [xbp-120h]
  __int64 v22; // [xsp+28h] [xbp-118h]
  _QWORD v23[2]; // [xsp+30h] [xbp-110h] BYREF
  int v24; // [xsp+44h] [xbp-FCh] BYREF
  __int64 v25; // [xsp+48h] [xbp-F8h] BYREF
  __int64 v26; // [xsp+50h] [xbp-F0h] BYREF
  __int64 v27; // [xsp+58h] [xbp-E8h] BYREF
  _BYTE v28[128]; // [xsp+60h] [xbp-E0h] BYREF

  v27 = -1;
  v25 = 0;
  conn = self->conn;
  if ( conn )
  {
    max_tx_udp_payload_size = ngtcp2_conn_get_max_tx_udp_payload_size(conn, a2);
    send_quantum = ngtcp2_conn_get_send_quantum(self->conn);
    v6 = send_quantum / max_tx_udp_payload_size;
    if ( send_quantum / max_tx_udp_payload_size >= 0x20 )
      v6 = 32;
    if ( v6 <= 1 )
      v6 = 1;
    v21 = v6;
    v7 = ngtcp2_system_timestamp(send_quantum);
    v8 = 0;
    v9 = 0;
    while ( 1 )
    {
      v22 = v9;
      while ( 1 )
      {
        offset = self->ack.offset;
        length = self->ack.length;
        if ( self->h3conn )
        {
          max_data_left = ngtcp2_conn_get_max_data_left(self->conn);
          v13 = max_data_left != 0;
          v24 = 0;
          v27 = -1;
          if ( v8 || max_data_left == 0 )
          {
            v14 = 0;
            v15 = 0;
          }
          else
          {
            v14 = nghttp3_conn_writev_stream(self->h3conn, &v27, &v24, v28, 8);
            if ( v14 < 0 )
            {
              -[DLWXHTTPSocket closeWithReason:](
                self,
                "closeWithReason:",
                CFSTR("nghttp3_conn_writev_stream returned error: %s"),
                nghttp3_strerror(v14));
              return;
            }
            v15 = v24 ? 3LL : 1LL;
          }
        }
        else
        {
          v13 = 0;
          v14 = 0;
          v15 = 0;
          v24 = 0;
          v27 = -1;
        }
        if ( v14 )
          v16 = 1;
        else
          v16 = length == offset;
        v17 = v16;
        if ( ((v8 | v17) & 1) == 0 )
          goto LABEL_38;
        v18 = ngtcp2_conn_writev_stream_versioned(
                self->conn,
                0,
                1,
                &v25,
                self->buf,
                max_tx_udp_payload_size,
                &v26,
                v15,
                v27,
                v28,
                v14,
                v7);
        if ( !v18 )
          goto LABEL_38;
        v19 = v18;
        if ( v27 != -1 && (v26 & 0x8000000000000000LL) == 0 )
        {
          self->ack.length += v26;
          v20 = nghttp3_conn_add_write_offset(self->h3conn);
          if ( (_DWORD)v20 )
          {
            -[DLWXHTTPSocket closeWithReason:](
              self,
              "closeWithReason:",
              CFSTR("nghttp3_conn_add_write_offset returned error: %s"),
              nghttp3_strerror(v20));
            return;
          }
        }
        v8 = v19 < 1;
        if ( v19 >= 1 )
          break;
        if ( !v13 )
          goto LABEL_39;
        if ( v19 != -230 )
        {
          if ( v19 == -219 )
          {
            nghttp3_conn_shutdown_stream_write(self->h3conn, v27);
          }
          else
          {
            if ( v19 != -208 )
            {
LABEL_39:
              -[DLWXHTTPSocket closeWithReason:](
                self,
                "closeWithReason:",
                CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
                ngtcp2_strerror(v19));
              return;
            }
            nghttp3_conn_block_stream(self->h3conn, v27);
            self->flags |= 0x100u;
          }
        }
      }
      v23[0] = self->buf;
      v23[1] = v19;
      if ( !-[DLWXHTTP3Socket writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v23, 1, (unsigned __int8)v25) )
        break;
      v9 = v22 + 1;
      if ( v22 + 1 == v21 || !ngtcp2_conn_get_cwnd_left(self->conn) )
      {
LABEL_38:
        ngtcp2_conn_update_pkt_tx_time(self->conn, v7);
        -[DLWXHTTP3Socket updateFlushTimer](self, "updateFlushTimer");
        return;
      }
    }
    ngtcp2_conn_update_pkt_tx_time(self->conn, v7);
    -[DLWXHTTP3Socket handleSocketError](self, "handleSocketError");
  }
}
