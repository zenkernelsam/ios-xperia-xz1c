// -[DLWKcpSession kcpUpdate] @ 0x10016f0b0 size=0x158
void __cdecl -[DLWKcpSession kcpUpdate](DLWKcpSession *self, SEL a2)
{
  __int64 v3; // x20
  __int64 v4; // x0
  const __CFString *v5; // x2
  unsigned int v6; // w21
  unsigned int v7; // w21
  unsigned int v8; // w0
  __int64 v9; // x20
  DLWDispatchTimer *v10; // x19

  if ( self->kcp && (self->flags & 0x40) == 0 )
  {
    v3 = sub_10016CE58(self);
    ikcp_update(self->kcp, v3);
    v4 = ikcp_peeksize(self->kcp);
    if ( (int)v4 >= 1 )
    {
      -[DLWKcpSession setKcpBytesAvailable:](self, "setKcpBytesAvailable:", v4);
      -[DLWKcpSession kcpReceive](self, "kcpReceive");
    }
    if ( (unsigned int)v3 > -[DLWKcpSession lastActive](self, "lastActive") + 5000 )
    {
      v5 = CFSTR("kcp connection timeout");
LABEL_10:
      -[DLWKcpSession closeWithReason:](self, "closeWithReason:", v5);
      return;
    }
    v6 = -[DLWKcpSession noops](self, "noops");
    if ( v6 > -[DLWKcpSession maxNoops](self, "maxNoops") )
    {
      v5 = CFSTR("kcp auto expire error");
      goto LABEL_10;
    }
    v7 = -[DLWKcpSession lastActive](self, "lastActive");
    if ( (unsigned int)v3 > -[DLWKcpSession keepalive](self, "keepalive") + v7 )
      -[DLWKcpSession kcpNoop](self, "kcpNoop");
    v8 = ikcp_check(self->kcp, v3);
    if ( v8 <= (unsigned int)v3 )
      v9 = 10000000;
    else
      v9 = 1000000LL * (int)(v8 - v3);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession flushTimer](self, "flushTimer"));
    -[DLWDispatchTimer startAt:](v10, "startAt:", v9);
    objc_release(v10);
  }
}