// -[GCDAsyncSocket doWriteSecureData] @ 0x10021dde8
void __cdecl -[GCDAsyncSocket doWriteSecureData](GCDAsyncSocket *self, SEL a2)
{
  __int64 v3; // x0
  unsigned __int64 sslWriteCachedLength; // x21
  GCDAsyncWritePacket *currentWrite; // x8
  void *v6; // x20
  __int64 v7; // x2
  id v8; // x20
  size_t processed; // [xsp+8h] [xbp-28h] BYREF

  if ( !self->sslWriteCachedLength )
    goto LABEL_6;
  processed = 0;
  v3 = SSLWrite(self->sslContext, 0, 0, &processed);
  if ( (_DWORD)v3 == -9803 )
  {
    v8 = 0;
    v7 = 1;
LABEL_11:
    sslWriteCachedLength = 0;
    goto LABEL_12;
  }
  if ( (_DWORD)v3 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket sslError:](self, "sslError:", v3));
    v7 = 0;
    goto LABEL_11;
  }
  sslWriteCachedLength = self->sslWriteCachedLength;
  self->sslWriteCachedLength = 0;
  currentWrite = self->currentWrite;
  v6 = (void *)(currentWrite->bytesDone + sslWriteCachedLength);
  if ( (void *)-[NSData length](currentWrite->buffer, "length", v3) == v6 )
  {
    v7 = 0;
    v8 = 0;
LABEL_12:
    -[GCDAsyncSocket doWriteWithWaiting:bytesWritten:error:](
      self,
      "doWriteWithWaiting:bytesWritten:error:",
      v7,
      sslWriteCachedLength,
      v8);
    objc_release(v8);
    return;
  }
LABEL_6:
  if ( (self->config & 0x40) != 0 )
    -[GCDAsyncSocket doWriteXTLSData](self, "doWriteXTLSData");
  else
    -[GCDAsyncSocket doWriteTLSData](self, "doWriteTLSData");
}
