// -[DLWKcpSession enqueuePendingPacket:length:] @ 0x10016e524 size=0x134
void __cdecl -[DLWKcpSession enqueuePendingPacket:length:](
        DLWKcpSession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  unsigned __int64 pendingBytes; // x8
  bool v6; // cf
  unsigned int flags; // w9
  DLWLogger *v8; // x19
  NSString *v9; // x21
  GCDLinkedListQueue *pendingPackets; // x22
  NSData *v12; // x19

  pendingBytes = self->pendingBytes;
  if ( pendingBytes >> 22 )
    v6 = 0;
  else
    v6 = 0x400000 - pendingBytes >= a4;
  if ( v6 )
  {
    pendingPackets = self->pendingPackets;
    v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3));
    -[GCDLinkedListQueue addObject:](pendingPackets, "addObject:", v12);
    objc_release(v12);
    self->pendingBytes += a4;
  }
  else
  {
    flags = self->flags;
    if ( (flags & 0x80) == 0 )
    {
      self->flags = flags | 0x80;
      if ( byte_100804E10 == 1 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", a3, a4));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](
          v8,
          "log:format:",
          0,
          CFSTR("kcp session <%@> pending packet queue is full, dropping packets"),
          v9);
        objc_release(v9);
        objc_release(v8);
      }
    }
  }
}