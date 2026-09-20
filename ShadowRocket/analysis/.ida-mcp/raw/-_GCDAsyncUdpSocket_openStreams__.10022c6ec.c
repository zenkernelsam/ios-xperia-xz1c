// -[GCDAsyncUdpSocket openStreams:] @ 0x10022c6ec
bool __cdecl -[GCDAsyncUdpSocket openStreams:](GCDAsyncUdpSocket *self, SEL a2, id *a3)
{
  int v5; // w21
  int v6; // w0
  bool v7; // zf
  const __CFString *v8; // x2
  int v9; // w21
  int v10; // w0
  bool v11; // zf
  id v12; // x0
  bool v13; // w20

  if ( self->socket4FD != -1
    && ((v5 = CFReadStreamOpen(self->readStream4), v6 = CFWriteStreamOpen(self->writeStream4), v5)
      ? (v7 = v6 == 0)
      : (v7 = 1),
        v7) )
  {
    v8 = CFSTR("Error in CFStreamOpen() [IPv4]");
  }
  else
  {
    if ( self->socket6FD == -1
      || ((v9 = CFReadStreamOpen(self->readStream6), v10 = CFWriteStreamOpen(self->writeStream6), v9)
        ? (v11 = v10 == 0)
        : (v11 = 1),
          !v11) )
    {
      v12 = 0;
      v13 = 1;
      goto LABEL_19;
    }
    v8 = CFSTR("Error in CFStreamOpen() [IPv6]");
  }
  v12 = objc_retainAutoreleasedReturnValue(-[GCDAsyncUdpSocket otherError:](self, "otherError:", v8));
  if ( a3 )
  {
    v12 = objc_retainAutorelease(v12);
    v13 = 0;
    *a3 = v12;
  }
  else
  {
    v13 = 0;
  }
LABEL_19:
  objc_release(v12);
  return v13;
}
