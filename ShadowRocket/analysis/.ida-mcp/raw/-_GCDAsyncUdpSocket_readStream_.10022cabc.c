// -[GCDAsyncUdpSocket readStream] @ 0x10022cabc
__CFReadStream *__cdecl -[GCDAsyncUdpSocket readStream](GCDAsyncUdpSocket *self, SEL a2)
{
  __CFReadStream *result; // x0
  __int64 v4; // [xsp+8h] [xbp-18h] BYREF

  result = (__CFReadStream *)dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey);
  if ( result )
  {
    v4 = 0;
    if ( -[GCDAsyncUdpSocket createReadAndWriteStreams:](self, "createReadAndWriteStreams:", &v4) )
    {
      result = self->readStream4;
      if ( !result )
        return self->readStream6;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
