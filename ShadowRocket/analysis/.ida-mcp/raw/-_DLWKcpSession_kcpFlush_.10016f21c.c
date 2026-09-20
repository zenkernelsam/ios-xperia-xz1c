// -[DLWKcpSession kcpFlush] @ 0x10016f21c size=0x98
void __cdecl -[DLWKcpSession kcpFlush](DLWKcpSession *self, SEL a2)
{
  unsigned int v3; // w0
  IKCPCB *kcp; // x8
  unsigned int flags; // w8

  if ( self->kcp )
  {
    if ( (self->flags & 0x40) == 0 )
    {
      v3 = sub_10016CE58(self);
      kcp = self->kcp;
      kcp->var19 = v3;
      ikcp_flush((int)kcp);
      if ( -[DLWKcpSession hasSendSpace](self, "hasSendSpace") )
      {
        flags = self->flags;
        if ( (flags & 0x20) != 0 )
        {
          self->flags = flags & 0xFFFFFFDF;
          -[DLWKcpSession handshakeQueueStreams](self, "handshakeQueueStreams");
          -[DLWKcpSession kcpUpdate](self, "kcpUpdate");
        }
        -[DLWKcpSession resumeWriteSource](self, "resumeWriteSource");
      }
    }
  }
}