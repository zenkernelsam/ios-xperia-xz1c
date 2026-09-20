// -[DLWHysteriaSession doWriteDataWithSocket:] @ 0x10019e31c size=0x9ec
void __cdecl -[DLWHysteriaSession doWriteDataWithSocket:](DLWHysteriaSession *self, SEL a2, id a3)
{
  id v4; // x28
  DLWHysteriaWritePacket *currentWrite; // x19
  unsigned int v6; // w0
  unsigned int flags; // w8
  unsigned __int64 v8; // x24
  __int64 streamId; // x23
  NSNumber *v10; // x19
  NSMutableDictionary *v11; // x25
  DLWHysteriaId *v12; // x22
  DLWHysteriaWritePacket *v13; // x8
  DLWHysteriaId *v14; // x23
  unsigned __int64 v15; // x22
  NSMutableDictionary *v16; // x25
  NSNumber *v17; // x26
  DLWLogger *v18; // x25
  NSString *v19; // x0
  NSString *v20; // x26
  NSMutableDictionary *v21; // x25
  NSMutableDictionary *v22; // x25
  NSNumber *v23; // x26
  __int64 v24; // x0
  DLWLogger *v25; // x22
  NSString *v26; // x23
  DLWHysteriaWritePacket *v27; // x0
  DLWHysteriaId *v28; // x0
  NSMutableDictionary *v29; // x25
  DLWHysteriaWritePacket *v30; // x8
  int v31; // w20
  __int64 v32; // x25
  unsigned __int64 send_quantum; // x0
  unsigned __int64 v34; // x8
  __int64 v35; // x28
  __int64 i; // x26
  __int64 v37; // x8
  unsigned int v38; // w9
  char *v39; // x0
  __int64 v40; // x0
  ngtcp2_conn *conn; // x0
  int lastError; // w8
  DLWLogger *v43; // x23
  NSString *v44; // x24
  DLWLogger *v45; // x24
  NSString *v46; // x25
  const char *v47; // x19
  DLWHysteriaWritePacket *v48; // x2
  OS_dispatch_queue *v49; // x23
  DLWHysteriaId *v50; // x0
  DLWHysteriaWritePacket *v51; // x0
  const char *v52; // x19
  char *v53; // x0
  DLWHysteriaWritePacket *v54; // x0
  const char *v55; // [xsp+0h] [xbp-D0h]
  const char *v56; // [xsp+8h] [xbp-C8h]
  unsigned __int64 v57; // [xsp+10h] [xbp-C0h]
  __int64 v58; // [xsp+18h] [xbp-B8h]
  __int64 v59; // [xsp+18h] [xbp-B8h]
  void *v60; // [xsp+38h] [xbp-98h]
  __int64 v61; // [xsp+40h] [xbp-90h]
  unsigned __int64 v62; // [xsp+48h] [xbp-88h]
  NSNumber *v63; // [xsp+48h] [xbp-88h]
  _QWORD block[5]; // [xsp+50h] [xbp-80h] BYREF
  __int64 pstreamId; // [xsp+78h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  if ( -[DLWHysteriaSession retryPendingDatagram](self, "retryPendingDatagram") )
  {
    currentWrite = self->currentWrite;
    v6 = (unsigned int)objc_msgSend(v4, "canAcceptBytes");
    if ( currentWrite )
    {
      if ( (v6 & 1) != 0 )
      {
        flags = self->flags;
        if ( (flags & 0x20000) != 0 )
        {
          self->flags = flags & 0xFFFDFFFF;
          -[DLWHysteriaSession updateAdjustTimer](self, "updateAdjustTimer");
        }
        v8 = -[DLWHysteriaWritePacket availableBytes](self->currentWrite, "availableBytes");
        streamId = self->currentWrite->streamId;
        pstreamId = -1;
        v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", streamId));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
        v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", v10));
        objc_release(v11);
        if ( v12 )
        {
          pstreamId = v12->pstreamId;
          if ( (self->flags & 0x400) == 0 )
          {
            v13 = self->currentWrite;
            if ( v13->datagram && v13->number == 1 )
            {
              v61 = streamId;
              v14 = v12;
              v15 = self->lastDatagramID + 1;
              pstreamId = v15;
              if ( -[NSData length](v13->buffer, "length") >= 4 )
              {
                -[NSData getBytes:length:](self->currentWrite->buffer, "getBytes:length:", &v14->sessionId, 4);
                v16 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession smap](self, "smap"));
                v17 = objc_retainAutoreleasedReturnValue(
                        +[NSNumber numberWithUnsignedInt:](
                          &OBJC_CLASS___NSNumber,
                          "numberWithUnsignedInt:",
                          v14->sessionId));
                -[NSMutableDictionary setObject:forKeyedSubscript:](v16, "setObject:forKeyedSubscript:", v10, v17);
                objc_release(v17);
                objc_release(v16);
              }
              if ( byte_100804E10 == 1 )
              {
                v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
                v20 = v19;
                v57 = v15;
                v59 = bswap32(v14->sessionId);
                v12 = v14;
                streamId = v61;
LABEL_24:
                -[DLWLogger log:format:](
                  v18,
                  "log:format:",
                  3,
                  CFSTR("hysteria session <%@> open datagram %u => %lld session id => %u"),
                  v19,
                  streamId,
                  v57,
                  v59);
LABEL_32:
                objc_release(v20);
                objc_release(v18);
                goto LABEL_35;
              }
              v12 = v14;
              streamId = v61;
            }
          }
        }
        else if ( (self->flags & 0x400) != 0 && self->currentWrite->datagram )
        {
          v62 = self->lastDatagramID + 1;
          pstreamId = v62;
          v12 = -[DLWHysteriaId initWithStreamId:sessionId:datagram:](
                  objc_alloc(&OBJC_CLASS___DLWHysteriaId),
                  "initWithStreamId:sessionId:datagram:",
                  streamId,
                  0,
                  self->currentWrite->datagram);
          v21 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v21, "setObject:forKeyedSubscript:", v12, v10);
          objc_release(v21);
          if ( -[NSData length](self->currentWrite->buffer, "length") >= 4 )
          {
            -[NSData getBytes:length:](self->currentWrite->buffer, "getBytes:length:", &v12->sessionId, 4);
            v22 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession smap](self, "smap"));
            v23 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v12->sessionId));
            -[NSMutableDictionary setObject:forKeyedSubscript:](v22, "setObject:forKeyedSubscript:", v10, v23);
            objc_release(v23);
            objc_release(v22);
          }
          if ( byte_100804E10 == 1 )
          {
            v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            v20 = v19;
            v59 = bswap32(v12->sessionId);
            v57 = v62;
            goto LABEL_24;
          }
        }
        else
        {
          v24 = ngtcp2_conn_open_bidi_stream(self->conn, &pstreamId, streamId);
          if ( (_DWORD)v24 )
          {
            if ( (_DWORD)v24 == -206 )
            {
              if ( byte_100804E10 == 1 )
              {
                v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                v26 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
                -[DLWLogger log:format:](
                  v25,
                  "log:format:",
                  3,
                  CFSTR("hysteria session <%@> ngtcp2_conn_open_bidi_stream error => %s"),
                  v26,
                  ngtcp2_strerror(4294967090LL));
                objc_release(v26);
                objc_release(v25);
              }
              -[NSMutableArray insertObject:atIndex:](self->writeQueue, "insertObject:atIndex:", self->currentWrite, 0);
              v27 = self->currentWrite;
              self->currentWrite = 0;
              objc_release(v27);
              -[DLWHysteriaSession reconnect](self, "reconnect");
              goto LABEL_98;
            }
            v12 = objc_retainAutoreleasedReturnValue(
                    +[NSString stringWithFormat:](
                      &OBJC_CLASS___NSString,
                      "stringWithFormat:",
                      CFSTR("can't create new stream => %s"),
                      ngtcp2_strerror(v24)));
            -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v12);
            goto LABEL_96;
          }
          v28 = objc_alloc(&OBJC_CLASS___DLWHysteriaId);
          v12 = -[DLWHysteriaId initWithStreamId:sessionId:datagram:](
                  v28,
                  "initWithStreamId:sessionId:datagram:",
                  pstreamId,
                  0,
                  self->currentWrite->datagram);
          v29 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v29, "setObject:forKeyedSubscript:", v12, v10);
          objc_release(v29);
          if ( byte_100804E10 == 1 )
          {
            v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            -[DLWLogger log:format:](
              v18,
              "log:format:",
              3,
              CFSTR("hysteria session <%@> open stream %u => %lld"),
              v20,
              streamId,
              pstreamId,
              v58);
            goto LABEL_32;
          }
        }
LABEL_35:
        v30 = self->currentWrite;
        v63 = v10;
        v60 = v4;
        if ( v30->datagram )
        {
          if ( (self->flags & 0x400) != 0 || v30->number )
          {
            v31 = 1;
            LODWORD(v32) = 0x80000000;
          }
          else
          {
            LODWORD(v32) = 0;
            v31 = 0;
          }
        }
        else
        {
          v31 = 0;
          LODWORD(v32) = v8 < ngtcp2_conn_get_cwnd_left(self->conn);
        }
        send_quantum = ngtcp2_conn_get_send_quantum(self->conn);
        v34 = send_quantum / self->mtu;
        if ( v34 >= 0x20 )
          v34 = 32;
        if ( v34 <= 1 )
          v35 = 1;
        else
          v35 = v34;
        for ( i = ngtcp2_system_timestamp(send_quantum);
              v8;
              v8 = -[DLWHysteriaWritePacket availableBytes](self->currentWrite, "availableBytes") )
        {
          if ( v8 >= 0x488 )
            v37 = 1160;
          else
            v37 = v8;
          if ( v8 >= 0x488 )
            v38 = v32;
          else
            v38 = 0;
          if ( v31 )
            v32 = (unsigned int)v32;
          else
            v32 = v38;
          if ( v31 )
            v8 = v37;
          v39 = -[NSData bytes](self->currentWrite->buffer, "bytes");
          v40 = -[DLWHysteriaSession sendBytes:length:streamId:flags:timestamp:](
                  self,
                  "sendBytes:length:streamId:flags:timestamp:",
                  &v39[self->currentWrite->bytesDone],
                  v8,
                  pstreamId,
                  v32,
                  i);
          if ( v40 < 1 )
            break;
          self->currentWrite->bytesDone += v40;
          if ( !--v35 )
            break;
          if ( self->lastError )
            break;
        }
        conn = self->conn;
        if ( conn && !self->pendingDatagram )
          ngtcp2_conn_update_pkt_tx_time(conn, i);
        lastError = self->lastError;
        v4 = v60;
        if ( !lastError )
        {
          if ( -[DLWHysteriaWritePacket availableBytes](self->currentWrite, "availableBytes") )
          {
            self->flags |= 0x20000u;
            -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
            -[DLWHysteriaSession updateAdjustTimer](self, "updateAdjustTimer");
            objc_msgSend(v60, "suspendWriteSource");
            objc_msgSend(v60, "resumeReadSource");
          }
          else
          {
            -[DLWHysteriaSession notifyDidWriteData](self, "notifyDidWriteData");
          }
          v50 = v12;
          goto LABEL_97;
        }
        if ( lastError < 1 )
        {
          if ( (unsigned int)(lastError + 221) <= 2 )
          {
            if ( byte_100804E10 == 1 )
            {
              v45 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v46 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
              if ( v31 )
                v47 = "datagram";
              else
                v47 = "stream";
              v56 = v47;
              v10 = v63;
              -[DLWLogger log:format:](
                v45,
                "log:format:",
                0,
                CFSTR("hysteria session <%@> write %s => %u error => %s"),
                v46,
                v56,
                streamId,
                ngtcp2_strerror((unsigned int)self->lastError));
              objc_release(v46);
              objc_release(v45);
            }
            self->lastError = 0;
            v48 = self->currentWrite;
            if ( v48->bytesDone && !v48->datagram )
            {
              -[NSMutableArray addObject:](self->ackQueue, "addObject:");
              v48 = self->currentWrite;
            }
            self->currentWrite = 0;
            objc_release(v48);
            -[DLWHysteriaSession notifyDidCloseWithStreamId:](self, "notifyDidCloseWithStreamId:", streamId);
            if ( !-[NSMutableArray count](self->writeQueue, "count") )
            {
              -[DLWHysteriaSession flushEgress](self, "flushEgress");
              goto LABEL_96;
            }
            -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
            v49 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
            block[0] = _NSConcreteStackBlock;
            block[1] = 3254779904LL;
            block[2] = sub_10019ED08;
            block[3] = &unk_100718448;
            block[4] = self;
            dispatch_async((dispatch_queue_t)v49, block);
LABEL_95:
            objc_release(v49);
LABEL_96:
            v50 = v12;
LABEL_97:
            objc_release(v50);
LABEL_98:
            objc_release(v10);
            goto LABEL_99;
          }
          v54 = self->currentWrite;
          self->currentWrite = 0;
          objc_release(v54);
          if ( v31 )
            v52 = "datagram";
          else
            v52 = "stream";
          v53 = (char *)ngtcp2_strerror((unsigned int)self->lastError);
        }
        else
        {
          if ( lastError == 55 || lastError == 35 )
          {
            if ( byte_100804E10 == 1 )
            {
              v43 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v44 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
              -[DLWLogger log:format:](
                v43,
                "log:format:",
                3,
                CFSTR("hysteria session <%@> queue blocked datagram => %s"),
                v44,
                strerror(self->lastError));
              objc_release(v44);
              objc_release(v43);
            }
            self->lastError = 0;
            -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
            goto LABEL_96;
          }
          v51 = self->currentWrite;
          self->currentWrite = 0;
          objc_release(v51);
          if ( v31 )
            v52 = "datagram";
          else
            v52 = "stream";
          v53 = strerror(self->lastError);
        }
        v55 = v52;
        v10 = v63;
        v49 = objc_retainAutoreleasedReturnValue(
                +[NSString stringWithFormat:](
                  &OBJC_CLASS___NSString,
                  "stringWithFormat:",
                  CFSTR("write %s => %u error => %s"),
                  v55,
                  streamId,
                  v53));
        -[DLWHysteriaSession closeWithReason:](self, "closeWithReason:", v49);
        goto LABEL_95;
      }
      objc_msgSend(v4, "resumeWriteSource");
    }
    else if ( v6 )
    {
      objc_msgSend(v4, "suspendWriteSource");
    }
    -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
  }
LABEL_99:
  objc_release(v4);
}