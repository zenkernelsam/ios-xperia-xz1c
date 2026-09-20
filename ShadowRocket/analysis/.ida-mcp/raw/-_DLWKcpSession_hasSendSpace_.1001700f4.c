// -[DLWKcpSession hasSendSpace] @ 0x1001700f4 size=0x54
bool __cdecl -[DLWKcpSession hasSendSpace](DLWKcpSession *self, SEL a2)
{
  IKCPCB *kcp; // x0
  IKCPCB *v4; // x8

  kcp = self->kcp;
  if ( kcp )
  {
    LODWORD(kcp) = ikcp_waitsnd(kcp, a2);
    v4 = self->kcp;
    LOBYTE(kcp) = (unsigned int)kcp < v4->var14 && (unsigned int)kcp < v4->var16;
  }
  return (char)kcp;
}