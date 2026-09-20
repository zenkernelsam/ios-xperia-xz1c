// -[DLWHysteriaSession maybeDequeueWrite] @ 0x10019ee04 size=0x304
void __cdecl -[DLWHysteriaSession maybeDequeueWrite](DLWHysteriaSession *self, SEL a2)
{
  unsigned int *p_flags; // x28
  DLWHysteriaWritePacket *v4; // x0
  DLWHysteriaWritePacket *currentWrite; // x8
  DLWHysteriaWritePacket *v6; // x8
  NSMutableIndexSet *v7; // x23
  unsigned int v8; // w24
  NSMutableDictionary *v9; // x23
  NSNumber *v10; // x24
  void *v11; // x25
  DLWLogger *v12; // x23
  NSString *v13; // x24
  __int64 streamId; // x2
  DLWHysteriaWritePacket *v15; // x2
  DLWLogger *v16; // x23
  NSString *v17; // x24
  DLWDispatchUDPSocket *v18; // x20
  objc_super v19; // [xsp+20h] [xbp-60h] BYREF

  if ( (self->flags & 1) == 0 )
  {
    -[DLWHysteriaSession flushEgress](self, "flushEgress");
    return;
  }
  if ( !self->currentWrite )
  {
    p_flags = &self->flags;
    do
    {
      if ( !-[NSMutableArray count](self->writeQueue, "count") )
      {
        if ( !self->currentWrite )
          -[DLWHysteriaSession flushEgress](self, "flushEgress");
        return;
      }
      v4 = (DLWHysteriaWritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
      currentWrite = self->currentWrite;
      self->currentWrite = v4;
      objc_release(currentWrite);
      v6 = self->currentWrite;
      if ( (*((_BYTE *)p_flags + 1) & 4) != 0 && !v6->datagram && !v6->number )
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
        v8 = (unsigned int)-[NSMutableIndexSet containsIndex:](v7, "containsIndex:", self->currentWrite->streamId);
        objc_release(v7);
        if ( !v8 )
        {
          if ( byte_100804E10 == 1 )
          {
            v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v17 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
            -[DLWLogger log:format:](
              v16,
              "log:format:",
              3,
              CFSTR("hysteria session <%@> skip closed stream initial write => <%u>"),
              v17,
              self->currentWrite->streamId);
            objc_release(v17);
            objc_release(v16);
          }
          goto LABEL_18;
        }
        v6 = self->currentWrite;
      }
      if ( !v6->number
        || (v9 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map")),
            v10 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithUnsignedInt:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithUnsignedInt:",
                      self->currentWrite->streamId)),
            v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", v10)),
            objc_release(v11),
            objc_release(v10),
            objc_release(v9),
            v11) )
      {
        v18 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession socket](self, "socket"));
        -[DLWHysteriaSession doWriteDataWithSocket:](self, "doWriteDataWithSocket:", v18);
        objc_release(v18);
        return;
      }
      if ( byte_100804E10 == 1 )
      {
        v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v12,
          "log:format:",
          3,
          CFSTR("hysteria session <%@> stream not found => <%u> number=> %lu"),
          v13,
          self->currentWrite->streamId,
          self->currentWrite->number);
        objc_release(v13);
        objc_release(v12);
      }
      streamId = self->currentWrite->streamId;
      v19.receiver = self;
      v19.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
      -[DLWMuxWindowSession notifyDidCloseWithStreamId:](&v19, "notifyDidCloseWithStreamId:", streamId);
      v15 = self->currentWrite;
      if ( v15->bytesDone && !v15->datagram )
      {
        -[NSMutableArray addObject:](self->ackQueue, "addObject:");
LABEL_18:
        v15 = self->currentWrite;
      }
      self->currentWrite = 0;
      objc_release(v15);
    }
    while ( !self->currentWrite );
  }
}