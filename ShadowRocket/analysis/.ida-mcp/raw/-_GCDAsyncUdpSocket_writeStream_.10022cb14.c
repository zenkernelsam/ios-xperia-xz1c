// -[GCDAsyncUdpSocket writeStream] @ 0x10022cb14
__CFWriteStream *__cdecl -[GCDAsyncUdpSocket writeStream](GCDAsyncUdpSocket *self, SEL a2)
{
  __CFWriteStream *result; // x0
  __int64 v4; // [xsp+8h] [xbp-18h] BYREF

  result = (__CFWriteStream *)dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey);
  if ( result )
  {
    v4 = 0;
    if ( -[GCDAsyncUdpSocket createReadAndWriteStreams:](self, "createReadAndWriteStreams:", &v4) )
    {
      result = self->writeStream4;
      if ( !result )
        return self->writeStream6;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
