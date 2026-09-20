// -[GCDAsyncUdpSocket closeReadAndWriteStreams] @ 0x10022c80c
void __cdecl -[GCDAsyncUdpSocket closeReadAndWriteStreams](GCDAsyncUdpSocket *self, SEL a2)
{
  __CFReadStream *readStream4; // x0
  __CFWriteStream *writeStream4; // x0
  __CFReadStream *readStream6; // x0
  __CFWriteStream *writeStream6; // x0

  readStream4 = self->readStream4;
  if ( readStream4 )
  {
    CFReadStreamSetClient(readStream4, 0, 0, 0);
    CFReadStreamClose(self->readStream4);
    CFRelease(self->readStream4);
    self->readStream4 = 0;
  }
  writeStream4 = self->writeStream4;
  if ( writeStream4 )
  {
    CFWriteStreamSetClient(writeStream4, 0, 0, 0);
    CFWriteStreamClose(self->writeStream4);
    CFRelease(self->writeStream4);
    self->writeStream4 = 0;
  }
  readStream6 = self->readStream6;
  if ( readStream6 )
  {
    CFReadStreamSetClient(readStream6, 0, 0, 0);
    CFReadStreamClose(self->readStream6);
    CFRelease(self->readStream6);
    self->readStream6 = 0;
  }
  writeStream6 = self->writeStream6;
  if ( writeStream6 )
  {
    CFWriteStreamSetClient(writeStream6, 0, 0, 0);
    CFWriteStreamClose(self->writeStream6);
    CFRelease(self->writeStream6);
    self->writeStream6 = 0;
  }
}
