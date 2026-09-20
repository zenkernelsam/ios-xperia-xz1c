// -[GCDAsyncUdpSocket createReadAndWriteStreams:] @ 0x10022c0f8
bool __cdecl -[GCDAsyncUdpSocket createReadAndWriteStreams:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  id v4; // x21
  bool v5; // w19
  CFSocketNativeHandle socket4FD; // w1
  __CFReadStream *readStream4; // x0
  CFSocketNativeHandle socket6FD; // w1
  const __CFString *v11; // x2
  const __CFString *v12; // x20
  __CFReadStream *v13; // x0
  __CFWriteStream *writeStream4; // x0
  __CFReadStream *readStream6; // x0
  __CFWriteStream *writeStream6; // x0
  id v17; // x0

  if ( self->readStream4 || self->writeStream4 || self->readStream6 || self->writeStream6 )
    goto LABEL_5;
  socket4FD = self->socket4FD;
  if ( socket4FD == -1 )
  {
    socket6FD = self->socket6FD;
    if ( socket6FD == -1 )
    {
      v11 = CFSTR("Cannot create streams without a file descriptor");
      goto LABEL_20;
    }
  }
  else
  {
    CFStreamCreatePairWithSocket(0, socket4FD, &self->readStream4, &self->writeStream4);
    readStream4 = self->readStream4;
    if ( !readStream4 || !self->writeStream4 )
    {
      v11 = CFSTR("Error in CFStreamCreatePairWithSocket() [IPv4]");
      goto LABEL_20;
    }
    socket6FD = self->socket6FD;
    if ( socket6FD == -1 )
      goto LABEL_17;
  }
  CFStreamCreatePairWithSocket(0, socket6FD, &self->readStream6, &self->writeStream6);
  if ( self->readStream6 && self->writeStream6 )
  {
    readStream4 = self->readStream4;
LABEL_17:
    v12 = kCFStreamPropertyShouldCloseNativeSocket;
    CFReadStreamSetProperty(readStream4, kCFStreamPropertyShouldCloseNativeSocket, kCFBooleanFalse);
    CFWriteStreamSetProperty(self->writeStream4, v12, kCFBooleanFalse);
    CFReadStreamSetProperty(self->readStream6, v12, kCFBooleanFalse);
    CFWriteStreamSetProperty(self->writeStream6, v12, kCFBooleanFalse);
LABEL_5:
    v4 = 0;
    v5 = 1;
    goto LABEL_6;
  }
  v11 = CFSTR("Error in CFStreamCreatePairWithSocket() [IPv6]");
LABEL_20:
  v4 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket otherError:](self, "otherError:", v11));
  v13 = self->readStream4;
  if ( v13 )
  {
    CFReadStreamClose(v13);
    CFRelease(self->readStream4);
    self->readStream4 = 0;
  }
  writeStream4 = self->writeStream4;
  if ( writeStream4 )
  {
    CFWriteStreamClose(writeStream4);
    CFRelease(self->writeStream4);
    self->writeStream4 = 0;
  }
  readStream6 = self->readStream6;
  if ( readStream6 )
  {
    CFReadStreamClose(readStream6);
    CFRelease(self->readStream6);
    self->readStream6 = 0;
  }
  writeStream6 = self->writeStream6;
  if ( writeStream6 )
  {
    CFWriteStreamClose(writeStream6);
    CFRelease(self->writeStream6);
    self->writeStream6 = 0;
  }
  if ( a3 )
  {
    v17 = objc_retainAutorelease(v4);
    v5 = 0;
    *a3 = v4;
  }
  else
  {
    v5 = 0;
  }
LABEL_6:
  objc_release(v4);
  return v5;
}
