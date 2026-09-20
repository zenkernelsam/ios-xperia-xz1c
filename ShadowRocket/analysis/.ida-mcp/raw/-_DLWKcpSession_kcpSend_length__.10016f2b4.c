// -[DLWKcpSession kcpSend:length:] @ 0x10016f2b4 size=0x94
signed __int64 __cdecl -[DLWKcpSession kcpSend:length:](
        DLWKcpSession *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  __int64 v6; // x0
  int v7; // w21
  IKCPCB *kcp; // x22
  __int64 v9; // x0

  if ( !self->kcp || (self->flags & 0x40) != 0 )
    return 0;
  v6 = ikcp_send();
  v7 = v6;
  kcp = self->kcp;
  v9 = sub_10016CE58(v6);
  ikcp_update(kcp, v9);
  if ( v7 == -2 )
    self->flags |= 0x20u;
  return a4;
}