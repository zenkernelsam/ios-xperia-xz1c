// -[DLWTUICSession doWriteQuicDataWithItem:datagram:socket:] @ 0x1000978b0 size=0x3cc
void __cdecl -[DLWTUICSession doWriteQuicDataWithItem:datagram:socket:](
        DLWTUICSession *self,
        SEL a2,
        id a3,
        bool a4,
        id a5)
{
  _BOOL4 v6; // w22
  __int64 v8; // x1
  unsigned __int64 max_tx_udp_payload_size; // x23
  unsigned __int64 send_quantum; // x0
  unsigned __int64 v11; // x8
  __int64 v12; // x20
  __int64 v13; // x23
  unsigned __int64 v14; // x0
  __int64 v15; // x24
  __int64 v16; // x8
  unsigned __int64 v17; // x25
  char *v18; // x26
  unsigned __int64 bytesDone; // x28
  char *v20; // x4
  __int64 v21; // x0
  DLWTUICWritePacket *currentWrite; // x0
  int lastError; // w8
  __int64 streamId; // x22
  DLWLogger *v25; // x22
  NSString *v26; // x23
  void *v27; // x19
  DLWTUICWritePacket *v28; // x2
  OS_dispatch_queue *v29; // x21
  char *v30; // x0
  NSString *v31; // x22
  id v32; // [xsp+18h] [xbp-98h]
  _QWORD *v33; // [xsp+28h] [xbp-88h]
  _QWORD block[4]; // [xsp+30h] [xbp-80h] BYREF
  id v35; // [xsp+50h] [xbp-60h] BYREF
  id location; // [xsp+58h] [xbp-58h] BYREF

  v6 = a4;
  v33 = objc_retain(a3);
  v32 = objc_retain(a5);
  max_tx_udp_payload_size = ngtcp2_conn_get_max_tx_udp_payload_size(self->conn, v8);
  send_quantum = ngtcp2_conn_get_send_quantum(self->conn);
  v11 = send_quantum / max_tx_udp_payload_size;
  if ( send_quantum / max_tx_udp_payload_size >= 0x20 )
    v11 = 32;
  if ( v11 <= 1 )
    v12 = 1;
  else
    v12 = v11;
  v13 = ngtcp2_system_timestamp(send_quantum);
  v14 = -[DLWTUICWritePacket availableBytes](self->currentWrite, "availableBytes");
  if ( v6 )
    v15 = 0x80000000LL;
  else
    v15 = 0;
  for ( ; v14; v14 = -[DLWTUICWritePacket availableBytes](self->currentWrite, "availableBytes") )
  {
    v16 = 1160;
    if ( v14 < 0x488 )
      v16 = v14;
    if ( v6 )
      v17 = v16;
    else
      v17 = v14;
    v18 = -[NSData bytes](self->currentWrite->buffer, "bytes");
    bytesDone = self->currentWrite->bytesDone;
    if ( v6 )
      v20 = (char *)-[DLWTUICSession datagramId](self, "datagramId") + 4;
    else
      v20 = (char *)v33[2];
    v21 = -[DLWTUICSession sendBytes:length:streamId:flags:timestamp:](
            self,
            "sendBytes:length:streamId:flags:timestamp:",
            &v18[bytesDone],
            v17,
            v20,
            v15,
            v13);
    if ( v21 < 1 )
      break;
    self->currentWrite->bytesDone += v21;
    if ( !--v12 )
      break;
    if ( self->lastError )
      break;
  }
  ngtcp2_conn_update_pkt_tx_time(self->conn, v13);
  currentWrite = self->currentWrite;
  lastError = self->lastError;
  if ( !lastError )
  {
    if ( -[DLWTUICWritePacket availableBytes](currentWrite, "availableBytes") )
    {
      self->flags |= 0x200u;
      -[DLWTUICSession updateFlushTimer](self, "updateFlushTimer");
      -[DLWTUICSession updateAdjustTimer](self, "updateAdjustTimer");
      v27 = v32;
      objc_msgSend(v32, "suspendWriteSource");
      goto LABEL_41;
    }
    -[DLWTUICSession notifyDidWriteData](self, "notifyDidWriteData");
LABEL_40:
    v27 = v32;
    goto LABEL_41;
  }
  streamId = currentWrite->streamId;
  if ( lastError < 1 )
  {
    if ( (unsigned int)(lastError + 221) <= 2 )
    {
      self->lastError = 0;
      v28 = self->currentWrite;
      if ( v28->bytesDone && !v28->skiping )
      {
        -[NSMutableArray addObject:](self->ackQueue, "addObject:");
        v28 = self->currentWrite;
      }
      self->currentWrite = 0;
      objc_release(v28);
      -[DLWTUICSession notifyDidCloseWithStreamId:](self, "notifyDidCloseWithStreamId:", streamId);
      objc_initWeak(&location, self);
      v29 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_100097C90;
      block[3] = &unk_100718478;
      objc_copyWeak(&v35, &location);
      dispatch_async((dispatch_queue_t)v29, block);
      objc_release(v29);
      objc_destroyWeak(&v35);
      objc_destroyWeak(&location);
      goto LABEL_40;
    }
    self->currentWrite = 0;
    objc_release(currentWrite);
    v30 = (char *)ngtcp2_strerror((unsigned int)self->lastError);
    goto LABEL_39;
  }
  if ( lastError != 55 && lastError != 35 )
  {
    self->currentWrite = 0;
    objc_release(currentWrite);
    v30 = strerror(self->lastError);
LABEL_39:
    v31 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("write stream => %u error => %s"),
              streamId,
              v30));
    -[DLWTUICSession closeWithReason:](self, "closeWithReason:", v31);
    objc_release(v31);
    goto LABEL_40;
  }
  if ( byte_100804E10 == 1 )
  {
    v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v25,
      "log:format:",
      3,
      CFSTR("tuic session <%@> sendmsg error => %s"),
      v26,
      strerror(self->lastError));
    objc_release(v26);
    objc_release(v25);
  }
  self->lastError = 0;
  -[DLWTUICSession updateFlushTimer](self, "updateFlushTimer");
  v27 = v32;
  objc_msgSend(v32, "setCanAcceptBytes:", 0);
  objc_msgSend(v32, "resumeWriteSource");
LABEL_41:
  objc_release(v27);
  objc_release(v33);
}