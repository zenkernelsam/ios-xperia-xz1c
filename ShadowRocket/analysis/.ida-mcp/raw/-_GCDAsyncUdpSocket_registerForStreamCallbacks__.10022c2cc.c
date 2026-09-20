// -[GCDAsyncUdpSocket registerForStreamCallbacks:] @ 0x10022c2cc
bool __cdecl -[GCDAsyncUdpSocket registerForStreamCallbacks:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  __CFReadStream *readStream4; // x0
  int v6; // w21
  int v7; // w0
  const __CFString *v8; // x2
  __CFReadStream *readStream6; // x0
  int v10; // w21
  int v11; // w0
  id v12; // x21
  bool v13; // w20
  __CFReadStream *v14; // x0
  __CFWriteStream *writeStream4; // x0
  __CFReadStream *v16; // x0
  __CFWriteStream *writeStream6; // x0
  id v18; // x0

  self->streamContext.version = 0;
  self->streamContext.info = self;
  self->streamContext.release = 0;
  self->streamContext.copyDescription = 0;
  self->streamContext.retain = 0;
  if ( self->socket4FD != -1 )
  {
    readStream4 = self->readStream4;
    if ( !readStream4 || !self->writeStream4 )
    {
      v8 = CFSTR("Read/Write stream4 is null");
      goto LABEL_14;
    }
    v6 = CFReadStreamSetClient(
           readStream4,
           0x18u,
           (CFReadStreamClientCallBack)sub_10022C474,
           (CFStreamClientContext *)&self->streamContext);
    v7 = CFWriteStreamSetClient(
           self->writeStream4,
           0x18u,
           (CFWriteStreamClientCallBack)sub_10022C580,
           (CFStreamClientContext *)&self->streamContext);
    v8 = CFSTR("Error in CFStreamSetClient(), [IPv4]");
    if ( !v6 || !v7 )
      goto LABEL_14;
  }
  if ( self->socket6FD == -1 )
  {
LABEL_11:
    v12 = 0;
    v13 = 1;
    goto LABEL_25;
  }
  readStream6 = self->readStream6;
  if ( readStream6 && self->writeStream6 )
  {
    v10 = CFReadStreamSetClient(
            readStream6,
            0x18u,
            (CFReadStreamClientCallBack)sub_10022C474,
            (CFStreamClientContext *)&self->streamContext);
    v11 = CFWriteStreamSetClient(
            self->writeStream6,
            0x18u,
            (CFWriteStreamClientCallBack)sub_10022C580,
            (CFStreamClientContext *)&self->streamContext);
    v8 = CFSTR("Error in CFStreamSetClient() [IPv6]");
    if ( v10 && v11 )
      goto LABEL_11;
  }
  else
  {
    v8 = CFSTR("Read/Write stream6 is null");
  }
LABEL_14:
  v12 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket otherError:](self, "otherError:", v8));
  v14 = self->readStream4;
  if ( v14 )
    CFReadStreamSetClient(v14, 0, 0, 0);
  writeStream4 = self->writeStream4;
  if ( writeStream4 )
    CFWriteStreamSetClient(writeStream4, 0, 0, 0);
  v16 = self->readStream6;
  if ( v16 )
    CFReadStreamSetClient(v16, 0, 0, 0);
  writeStream6 = self->writeStream6;
  if ( writeStream6 )
    CFWriteStreamSetClient(writeStream6, 0, 0, 0);
  if ( a3 )
  {
    v18 = objc_retainAutorelease(v12);
    v13 = 0;
    *a3 = v12;
  }
  else
  {
    v13 = 0;
  }
LABEL_25:
  objc_release(v12);
  return v13;
}
