// -[DLWKcpSession doWriteData] @ 0x10016dca0 size=0x5e0
void __cdecl -[DLWKcpSession doWriteData](DLWKcpSession *self, SEL a2)
{
  unsigned int flags; // w8
  NSMutableDictionary *v4; // x22
  NSNumber *v5; // x23
  void *v6; // x19
  unsigned int v7; // w22
  signed __int64 v8; // x21
  __int64 v9; // x8
  unsigned __int64 v10; // x27
  unsigned __int64 v11; // x28
  DLWKcpWritePacket *v12; // x8
  unsigned __int64 bytesDone; // x21
  char *v14; // x23
  DLWKcpWritePacket *v15; // x8
  unsigned __int64 v16; // x24
  char *v17; // x8
  char *v18; // x21
  char *v19; // x22
  char *v20; // x23
  DLWSnappyStreamWriter *v21; // x24
  DLWSnappyStreamWriter *v22; // x24
  DLWLogger *v23; // x19
  NSString *v24; // x22
  DLWKcpWritePacket *currentWrite; // x0
  DLWLogger *v26; // x22
  NSString *v27; // x23
  DLWKcpWritePacket *v28; // x8
  void *v29; // x21
  DLWKcpWritePacket *v30; // x0
  DLWMuxSessionDelegate *v31; // x22
  OS_dispatch_queue *v32; // x23
  __int64 streamId; // [xsp+20h] [xbp-C0h]
  _QWORD block[4]; // [xsp+28h] [xbp-B8h] BYREF
  DLWMuxSessionDelegate *v35; // [xsp+48h] [xbp-98h]
  DLWKcpSession *v36; // [xsp+50h] [xbp-90h]
  int v37; // [xsp+58h] [xbp-88h]
  _BYTE v38[2]; // [xsp+60h] [xbp-80h] BYREF
  __int16 v39; // [xsp+62h] [xbp-7Eh]
  int v40; // [xsp+64h] [xbp-7Ch]
  _QWORD v41[4]; // [xsp+68h] [xbp-78h] BYREF

  flags = self->flags;
  if ( self->currentWrite )
  {
    if ( (flags & 8) == 0 )
    {
      -[DLWKcpSession resumeWriteSource](self, "resumeWriteSource");
      return;
    }
    if ( !-[DLWKcpSession hasSendSpace](self, "hasSendSpace") )
    {
      -[DLWKcpSession kcpUpdate](self, "kcpUpdate");
      return;
    }
    streamId = self->currentWrite->streamId;
    if ( -[DLWKcpSession kcpVersion](self, "kcpVersion") == 2 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession streams](self, "streams"));
      v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", streamId));
      v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", v5));
      objc_release(v5);
      objc_release(v4);
      if ( !v6 )
      {
        if ( byte_100804E10 == 1 )
        {
          v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v24 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v23,
            "log:format:",
            3,
            CFSTR("kcp session <%@> stream not found => %u"),
            v24,
            streamId);
          objc_release(v24);
          objc_release(v23);
        }
        currentWrite = self->currentWrite;
        self->currentWrite = 0;
        objc_release(currentWrite);
        -[DLWKcpSession maybeDequeueWrite](self, "maybeDequeueWrite");
        v6 = 0;
        goto LABEL_54;
      }
      v7 = (unsigned int)objc_msgSend(v6, "numWritten");
      v8 = v7 - (unsigned __int64)(unsigned int)objc_msgSend(v6, "peerConsumed");
      if ( v8 < 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v27 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
          -[DLWLogger log:format:](
            v26,
            "log:format:",
            0,
            CFSTR("kcp session <%@> stream <%u> peer consumed more than sent => %u, %u"),
            v27,
            streamId,
            objc_msgSend(v6, "numWritten"),
            objc_msgSend(v6, "peerConsumed"));
          objc_release(v27);
          objc_release(v26);
        }
        -[DLWKcpSession closeWithReason:](self, "closeWithReason:", CFSTR("peer consumed more than sent"));
        goto LABEL_54;
      }
      v9 = (unsigned int)objc_msgSend(v6, "peerWindow");
      v10 = v9 - v8;
      if ( v9 <= v8 )
      {
        self->flags &= ~8u;
        -[DLWKcpSession resumeReadSource](self, "resumeReadSource");
        -[DLWKcpSession suspendWriteSource](self, "suspendWriteSource");
LABEL_54:
        objc_release(v6);
        return;
      }
    }
    else
    {
      v10 = 0;
      v6 = 0;
    }
    if ( -[DLWKcpSession nocomp](self, "nocomp") )
      v11 = 0x8000;
    else
      v11 = 32752;
LABEL_17:
    v12 = self->currentWrite;
    while ( v12 )
    {
      bytesDone = v12->bytesDone;
      if ( bytesDone >= -[NSData length](v12->buffer, "length") )
        goto LABEL_44;
      v14 = -[NSData bytes](self->currentWrite->buffer, "bytes");
      v15 = self->currentWrite;
      v16 = v15->bytesDone;
      v17 = (char *)-[NSData length](v15->buffer, "length") - v16;
      if ( (unsigned __int64)v17 >= v11 )
        v17 = (char *)v11;
      if ( v10 >= (unsigned __int64)v17 )
        v18 = v17;
      else
        v18 = (char *)v10;
      if ( v6 )
        v19 = v18;
      else
        v19 = v17;
      v38[0] = -[DLWKcpSession kcpVersion](self, "kcpVersion");
      v38[1] = 2;
      v39 = (__int16)v19;
      v40 = streamId;
      self->currentWrite->bytesDone += (unsigned __int64)v19;
      v20 = &v14[v16];
      if ( -[DLWKcpSession nocomp](self, "nocomp") )
      {
        v41[0] = v38;
        v41[1] = 8;
        v41[2] = v20;
        v41[3] = v19;
        -[DLWKcpSession kcpSendv:iovcnt:](self, "kcpSendv:iovcnt:", v41, 2);
      }
      else
      {
        v21 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writer](self, "writer"));
        -[DLWSnappyStreamWriter input:length:](v21, "input:length:", v38, 8);
        objc_release(v21);
        v22 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writer](self, "writer"));
        -[DLWSnappyStreamWriter input:length:](v22, "input:length:", v20, v19);
        objc_release(v22);
      }
      if ( (self->flags & 0x40) != 0 )
        goto LABEL_54;
      v12 = self->currentWrite;
      if ( !v12 )
        goto LABEL_54;
      if ( (self->flags & 0x28) != 8 )
      {
        if ( v6 )
          objc_msgSend(v6, "setNumWritten:", (unsigned int)objc_msgSend(v6, "numWritten") + (unsigned int)v18);
LABEL_44:
        v28 = self->currentWrite;
        if ( v28 && (self->flags & 0x40) == 0 )
        {
          v29 = (void *)v28->bytesDone;
          if ( v29 == (void *)-[NSData length](v28->buffer, "length") )
          {
            v30 = self->currentWrite;
            self->currentWrite = 0;
            objc_release(v30);
            v31 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
            if ( v31 )
            {
              v32 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
              block[0] = _NSConcreteStackBlock;
              block[1] = 3254779904LL;
              block[2] = sub_10016E380;
              block[3] = &unk_10071CD50;
              v35 = objc_retain(v31);
              v36 = self;
              v37 = streamId;
              dispatch_async((dispatch_queue_t)v32, block);
              objc_release(v32);
              objc_release(v35);
            }
            -[DLWKcpSession maybeDequeueWrite](self, "maybeDequeueWrite");
            objc_release(v31);
          }
          else
          {
            self->flags &= ~8u;
            -[DLWKcpSession resumeReadSource](self, "resumeReadSource");
            if ( !-[GCDLinkedListQueue count](self->pendingPackets, "count") || (self->flags & 0x100) != 0 )
              -[DLWKcpSession suspendWriteSource](self, "suspendWriteSource");
            else
              -[DLWKcpSession resumeWriteSource](self, "resumeWriteSource");
          }
        }
        goto LABEL_54;
      }
      if ( v6 )
      {
        objc_msgSend(v6, "setNumWritten:", (unsigned int)objc_msgSend(v6, "numWritten") + (unsigned int)v18);
        goto LABEL_17;
      }
    }
    goto LABEL_54;
  }
  if ( (flags & 8) != 0 )
    -[DLWKcpSession suspendWriteSource](self, "suspendWriteSource");
}