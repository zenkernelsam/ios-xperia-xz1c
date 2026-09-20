// -[DLWQuicSocket doWriteData] @ 0x100044d74
void __cdecl -[DLWQuicSocket doWriteData](DLWQuicSocket *self, SEL a2)
{
  GCDAsyncWritePacket *currentWrite; // x0
  unsigned int flags; // w8
  bool v5; // zf
  unsigned __int64 v6; // x0
  unsigned __int64 v7; // x20
  __int64 v8; // x0
  int lastError; // w8
  GCDAsyncWritePacket *v10; // x0
  __int64 v11; // x0
  char *v12; // x0
  NSString *v13; // x20
  id v14; // x21

  currentWrite = self->currentWrite;
  flags = self->flags;
  if ( currentWrite )
    v5 = (self->flags & 0x10) == 0;
  else
    v5 = 0;
  if ( !v5 )
  {
    if ( (flags & 0x80) != 0 )
      -[DLWQuicSocket suspendWriteSource](self, "suspendWriteSource");
    return;
  }
  if ( (flags & 0x80) == 0 )
  {
    -[DLWQuicSocket resumeWriteSource](self, "resumeWriteSource");
    return;
  }
  v6 = -[GCDAsyncWritePacket availableBytes](currentWrite, "availableBytes");
  if ( v6 )
  {
    v7 = v6;
    do
    {
      v8 = -[DLWQuicSocket sendBytes:length:](
             self,
             "sendBytes:length:",
             (char *)-[NSData bytes](self->currentWrite->buffer, "bytes") + self->currentWrite->bytesDone,
             v7);
      if ( v8 < 1 )
        break;
      self->currentWrite->bytesDone += v8;
      v7 = -[GCDAsyncWritePacket availableBytes](self->currentWrite, "availableBytes");
    }
    while ( v7 );
  }
  lastError = self->lastError;
  if ( !lastError )
  {
    if ( !-[GCDAsyncWritePacket availableBytes](self->currentWrite, "availableBytes") )
    {
      -[DLWQuicSocket notifyDidWriteData](self, "notifyDidWriteData");
      return;
    }
LABEL_18:
    self->flags = self->flags & 0xFFEFFF7F | 0x100000;
    -[DLWQuicSocket suspendWriteSource](self, "suspendWriteSource");
    -[DLWQuicSocket resumeReadSource](self, "resumeReadSource");
    return;
  }
  if ( lastError == 55 )
  {
    self->lastError = 0;
    goto LABEL_18;
  }
  v10 = self->currentWrite;
  self->currentWrite = 0;
  objc_release(v10);
  v11 = (unsigned int)self->lastError;
  if ( (v11 & 0x80000000) != 0 )
    v12 = (char *)ngtcp2_strerror(v11);
  else
    v12 = strerror(v11);
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("quic socket write error => %s"),
            v12));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket otherError:](self, "otherError:", v13));
  -[DLWQuicSocket closeWithError:](self, "closeWithError:", v14);
  objc_release(v14);
  objc_release(v13);
}
