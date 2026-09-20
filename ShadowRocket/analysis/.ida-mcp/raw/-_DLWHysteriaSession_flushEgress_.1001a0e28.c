// -[DLWHysteriaSession flushEgress] @ 0x1001a0e28 size=0x300
void __cdecl -[DLWHysteriaSession flushEgress](DLWHysteriaSession *self, SEL a2)
{
  __int64 updated; // x0
  unsigned int flags; // w8
  __int64 v5; // x9
  __int64 v6; // x10
  DLWHysteriaWritePacket *currentWrite; // x8
  __int64 v8; // x20
  __int64 v9; // x25
  __int64 v10; // x9
  __int64 v11; // x7
  __int64 v12; // x0
  __int64 v13; // x0
  unsigned __int64 v14; // x21
  __int64 v15; // x1
  __int64 v16; // x2
  NSString *v17; // x0
  NSString *v18; // x20
  _QWORD v19[2]; // [xsp+28h] [xbp-108h] BYREF
  __int64 v20; // [xsp+38h] [xbp-F8h] BYREF
  __int64 v21; // [xsp+40h] [xbp-F0h] BYREF
  __int64 v22; // [xsp+48h] [xbp-E8h] BYREF
  _BYTE v23[128]; // [xsp+50h] [xbp-E0h] BYREF

  v22 = 0;
  if ( !self->conn )
    return;
  updated = -[DLWHysteriaSession retryPendingDatagram](self, "retryPendingDatagram");
  if ( !(_DWORD)updated )
    return;
  flags = self->flags;
  v5 = 13;
  if ( (flags & 0x40) == 0 )
    v5 = 0;
  v6 = 8;
  if ( (flags & 0x400) == 0 )
    v6 = 16;
  if ( (flags & 0x10) == 0 )
    v6 = 0;
  currentWrite = self->currentWrite;
  if ( currentWrite )
  {
LABEL_10:
    -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
    return;
  }
  v8 = 0;
  v9 = v6 + v5;
  while ( 1 )
  {
    if ( ((unsigned __int8)currentWrite & 1) == 0 )
      v8 = ngtcp2_system_timestamp(updated);
    v10 = -1;
    v20 = -1;
    v21 = -1;
    if ( (self->flags & 0x1000) != 0 )
    {
      LODWORD(v19[0]) = 0;
      v12 = nghttp3_conn_writev_stream(self->h3conn, &v21, v19, v23, 8);
      if ( v12 < 0 )
      {
        v17 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("nghttp3_conn_writev_stream returned error %s"),
                nghttp3_strerror(v12));
        goto LABEL_45;
      }
      v11 = LODWORD(v19[0]) ? 2LL : 1LL;
      v10 = v21;
    }
    else
    {
      v11 = 0;
      v12 = 0;
    }
    v13 = ngtcp2_conn_writev_stream_versioned(
            self->conn,
            0,
            1,
            &v22,
            &self->buf[v9],
            self->mtu,
            &v20,
            v11,
            v10,
            v23,
            v12,
            v8);
    v14 = v13;
    v16 = v20;
    v15 = v21;
    if ( v21 != -1 && v20 >= 1 )
      self->acked.sent += v20;
    if ( v13 < 0 )
      break;
    if ( (v16 & 0x8000000000000000LL) == 0 && (self->flags & 0x1000) != 0 )
    {
      updated = nghttp3_conn_add_write_offset(self->h3conn);
      if ( (_DWORD)updated )
      {
LABEL_41:
        v17 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("nghttp3_conn_add_write_offset returned error %s"),
                nghttp3_strerror(updated));
        goto LABEL_45;
      }
    }
    if ( !v14 )
    {
      ngtcp2_conn_update_pkt_tx_time(self->conn, v8);
      goto LABEL_10;
    }
    v19[0] = self->buf;
    v19[1] = v14 + v9;
    if ( !-[DLWHysteriaSession writeVecs:length:ecn:](self, "writeVecs:length:ecn:", v19, 1, (unsigned __int8)v22) )
      goto LABEL_10;
    updated = ngtcp2_conn_update_pkt_tx_time(self->conn, v8);
LABEL_32:
    currentWrite = (DLWHysteriaWritePacket *)(v14 >> 63);
    if ( self->currentWrite )
      goto LABEL_10;
  }
  if ( (self->flags & 0x1000) == 0 )
    goto LABEL_44;
  switch ( v13 )
  {
    case -230LL:
      updated = nghttp3_conn_add_write_offset(self->h3conn);
      if ( (_DWORD)updated )
        goto LABEL_41;
      goto LABEL_32;
    case -219LL:
      updated = nghttp3_conn_shutdown_stream_write(self->h3conn, v15);
      goto LABEL_32;
    case -208LL:
      updated = nghttp3_conn_block_stream(self->h3conn, v15);
      goto LABEL_32;
  }
LABEL_44:
  v17 = +[NSString stringWithFormat:](
          &OBJC_CLASS___NSString,
          "stringWithFormat:",
          CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
          ngtcp2_strerror(v13));
LABEL_45:
  v18 = objc_retainAutoreleasedReturnValue(v17);
  -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v18);
  objc_release(v18);
}