// -[DLWQuicSocket sendBytes:length:] @ 0x10003e108
signed __int64 __cdecl -[DLWQuicSocket sendBytes:length:](DLWQuicSocket *self, SEL a2, char *a3, unsigned __int64 a4)
{
  signed __int64 result; // x0
  __int64 v8; // x23
  signed __int64 streamId; // x25
  signed __int64 v10; // x24
  __int64 v11; // x22
  _QWORD v12[2]; // [xsp+28h] [xbp-78h] BYREF
  _QWORD v13[2]; // [xsp+38h] [xbp-68h] BYREF
  signed __int64 v14; // [xsp+48h] [xbp-58h] BYREF

  v14 = 0;
  result = (signed __int64)self->obfs;
  if ( result )
  {
    result = (signed __int64)objc_msgSend((id)result, "size");
    v8 = (unsigned int)result;
  }
  else
  {
    v8 = 0;
  }
  streamId = self->streamId;
  if ( streamId == -1 )
  {
    result = (signed __int64)-[DLWQuicSocket resetStreamId](self, "resetStreamId");
    streamId = self->streamId;
  }
  v10 = 0;
  while ( 1 )
  {
    v11 = ngtcp2_system_timestamp(result);
    v13[0] = &a3[v10];
    v13[1] = a4 - v10;
    result = ngtcp2_conn_writev_stream_versioned(
               self->conn,
               0,
               1,
               0,
               &self->buf[v8],
               1200,
               &v14,
               0,
               streamId,
               v13,
               1,
               v11);
    if ( !result )
    {
      ngtcp2_conn_update_pkt_tx_time(self->conn, v11);
      return 0;
    }
    if ( result >= 1 )
      break;
    if ( result != -230 )
    {
      self->lastError = result;
      return result;
    }
    v10 += v14;
    if ( v10 == a4 )
      streamId = -1;
  }
  v12[0] = self->buf;
  v12[1] = result + v8;
  -[DLWQuicSocket writeVecs:length:](self, "writeVecs:length:", v12, 1);
  ngtcp2_conn_update_pkt_tx_time(self->conn, v11);
  if ( v10 )
    return v10;
  else
    return v14;
}
