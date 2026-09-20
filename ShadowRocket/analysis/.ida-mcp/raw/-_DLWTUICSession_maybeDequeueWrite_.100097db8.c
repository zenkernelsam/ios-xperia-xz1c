// -[DLWTUICSession maybeDequeueWrite] @ 0x100097db8 size=0x240
void __cdecl -[DLWTUICSession maybeDequeueWrite](DLWTUICSession *self, SEL a2)
{
  DLWTUICWritePacket *v3; // x0
  DLWTUICWritePacket *currentWrite; // x8
  NSMutableDictionary *v5; // x22
  NSNumber *v6; // x23
  void *v7; // x24
  DLWLogger *v8; // x22
  NSString *v9; // x23
  __int64 streamId; // x2
  DLWTUICWritePacket *v11; // x2
  DLWDispatchUDPSocket *v12; // x20
  objc_super v13; // [xsp+10h] [xbp-60h] BYREF

  if ( (self->flags & 1) != 0 )
  {
    if ( !self->currentWrite )
    {
      while ( -[NSMutableArray count](self->writeQueue, "count") )
      {
        v3 = (DLWTUICWritePacket *)objc_retainAutoreleasedReturnValue(-[NSMutableArray popObject](self->writeQueue, "popObject"));
        currentWrite = self->currentWrite;
        self->currentWrite = v3;
        objc_release(currentWrite);
        if ( !self->currentWrite->number
          || (v5 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession map](self, "map")),
              v6 = objc_retainAutoreleasedReturnValue(
                     +[NSNumber numberWithUnsignedInt:](
                       &OBJC_CLASS___NSNumber,
                       "numberWithUnsignedInt:",
                       self->currentWrite->streamId)),
              v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6)),
              objc_release(v7),
              objc_release(v6),
              objc_release(v5),
              v7) )
        {
          v12 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
          -[DLWTUICSession doWriteDataWithSocket:](self, "doWriteDataWithSocket:", v12);
          objc_release(v12);
          return;
        }
        if ( byte_100804E10 == 1 )
        {
          v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v8,
            "log:format:",
            3,
            CFSTR("tuic session <%@> stream not found => %u"),
            v9,
            self->currentWrite->streamId);
          objc_release(v9);
          objc_release(v8);
        }
        streamId = self->currentWrite->streamId;
        v13.receiver = self;
        v13.super_class = (Class)&OBJC_CLASS___DLWTUICSession;
        -[DLWMuxWindowSession notifyDidCloseWithStreamId:](&v13, "notifyDidCloseWithStreamId:", streamId);
        v11 = self->currentWrite;
        if ( v11->bytesDone )
        {
          if ( !v11->skiping )
          {
            -[NSMutableArray addObject:](self->ackQueue, "addObject:");
            v11 = self->currentWrite;
          }
        }
        self->currentWrite = 0;
        objc_release(v11);
        if ( self->currentWrite )
          return;
      }
      if ( !self->currentWrite )
        -[DLWTUICSession flushEgress](self, "flushEgress");
    }
  }
  else
  {
    -[DLWTUICSession flushEgress](self, "flushEgress");
  }
}