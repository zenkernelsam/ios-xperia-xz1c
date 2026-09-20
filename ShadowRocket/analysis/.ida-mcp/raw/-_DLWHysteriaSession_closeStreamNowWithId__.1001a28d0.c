// -[DLWHysteriaSession closeStreamNowWithId:] @ 0x1001a28d0 size=0x504
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHysteriaSession closeStreamNowWithId:](DLWHysteriaSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x22
  NSNumber *v5; // x19
  NSMutableDictionary *v6; // x23
  _QWORD *v7; // x20
  DLWHysteriaWritePacket *currentWrite; // x0
  unsigned int flags; // w8
  signed __int64 v10; // x0
  signed __int64 v11; // x23
  NSString *v12; // x25
  NSMutableDictionary *v13; // x23
  NSMutableDictionary *v14; // x23
  NSNumber *v15; // x24
  DLWLogger *v16; // x23
  NSString *v17; // x0
  NSString *v18; // x24
  const char *v19; // x8
  DLWLogger *v20; // x23
  NSString *v21; // x24
  DLWHysteriaWritePacket *v22; // x0
  DLWLogger *v23; // x23
  NSString *v24; // x24
  NSMutableDictionary *v25; // x22
  void *v26; // x23
  DLWDispatchUDPSocket *v27; // x21
  void *v28; // x0
  DLWLogger *v29; // x23
  NSString *v30; // x21
  DLWLogger *v31; // [xsp+28h] [xbp-58h]

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v5));
  objc_release(v6);
  if ( !v7 )
    goto LABEL_36;
  if ( !self->pendingDatagram )
  {
    if ( (self->flags & 0x400) != 0 && (v7[3] & 1) == 0 )
    {
      currentWrite = self->currentWrite;
      if ( currentWrite )
      {
        if ( currentWrite->streamId == (_DWORD)v3
          && !currentWrite->number
          && -[DLWHysteriaWritePacket availableBytes](currentWrite, "availableBytes") )
        {
          self->currentWrite->closePending = 1;
          if ( byte_100804E10 != 1 )
            goto LABEL_39;
          v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v30 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v29,
            "log:format:",
            3,
            CFSTR("hysteria session <%@> defer close stream %u => %lld until initial write completes"),
            v30,
            v3,
            v7[2]);
          objc_release(v30);
          v28 = v29;
          goto LABEL_38;
        }
      }
    }
    if ( self->conn )
    {
      flags = self->flags;
      if ( (flags & 1) != 0 && ((flags & 0x400) == 0 || (v7[3] & 1) == 0) )
      {
        v10 = -[DLWHysteriaSession sendBytes:length:streamId:flags:](
                self,
                "sendBytes:length:streamId:flags:",
                0,
                0,
                v7[2],
                2);
        if ( !v10 )
          goto LABEL_3;
        v11 = v10;
        if ( v10 < 0 )
        {
          if ( byte_100804E10 == 1 )
          {
            v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            -[DLWLogger log:format:](
              v31,
              "log:format:",
              0,
              CFSTR("hysteria session <%@> close <%u> => <%lld> error => %s"),
              v12,
              v3,
              v7[2],
              ngtcp2_strerror(v11));
            objc_release(v12);
            objc_release(v31);
          }
          self->lastError = 0;
        }
      }
    }
    -[NSMutableIndexSet removeIndex:](self->deferredCloseStreamIds, "removeIndex:", (unsigned int)v3);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
    -[NSMutableDictionary removeObjectForKey:](v13, "removeObjectForKey:", v5);
    objc_release(v13);
    if ( *((_BYTE *)v7 + 24) == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession smap](self, "smap"));
      v15 = objc_retainAutoreleasedReturnValue(
              +[NSNumber numberWithUnsignedInt:](
                &OBJC_CLASS___NSNumber,
                "numberWithUnsignedInt:",
                *((unsigned int *)v7 + 2)));
      -[NSMutableDictionary removeObjectForKey:](v14, "removeObjectForKey:", v15);
      objc_release(v15);
      objc_release(v14);
    }
    if ( self->conn )
    {
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        v18 = v17;
        v19 = "stream";
        if ( *((_BYTE *)v7 + 24) )
          v19 = "datagram";
        -[DLWLogger log:format:](
          v16,
          "log:format:",
          3,
          CFSTR("hysteria session <%@> close %s %u => %lld"),
          v17,
          v19,
          v3,
          v7[2]);
        objc_release(v18);
        objc_release(v16);
      }
      if ( (self->flags & 1) == 0 && byte_100804E10 == 1 )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("hysteria session <%@> dishandshaked"), v21);
        objc_release(v21);
        objc_release(v20);
      }
      v22 = self->currentWrite;
      if ( v22 && v22->streamId == (_DWORD)v3 )
      {
        if ( byte_100804E10 == 1 )
        {
          v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v24 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v23,
            "log:format:",
            3,
            CFSTR("hysteria session <%@> close current stream <%u> => <%lld>"),
            v24,
            v3,
            v7[2]);
          objc_release(v24);
          objc_release(v23);
          v22 = self->currentWrite;
        }
        self->currentWrite = 0;
        objc_release(v22);
        -[DLWHysteriaSession maybeDequeueWrite](self, "maybeDequeueWrite");
      }
      else if ( (self->flags & 0x20000) != 0 )
      {
        -[DLWHysteriaSession notifyDidAdjustWindow](self, "notifyDidAdjustWindow");
      }
      else
      {
        -[DLWHysteriaSession flushEgress](self, "flushEgress");
      }
    }
LABEL_36:
    v25 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
    v26 = -[NSMutableDictionary count](v25, "count");
    objc_release(v25);
    if ( v26 )
      goto LABEL_39;
    -[DLWMuxSession setConsumed:](self, "setConsumed:", 0);
    v27 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeReadSource](v27, "resumeReadSource");
    v28 = v27;
LABEL_38:
    objc_release(v28);
    goto LABEL_39;
  }
LABEL_3:
  -[NSMutableIndexSet addIndex:](self->deferredCloseStreamIds, "addIndex:", (unsigned int)v3);
  -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
LABEL_39:
  objc_release(v7);
  objc_release(v5);
}