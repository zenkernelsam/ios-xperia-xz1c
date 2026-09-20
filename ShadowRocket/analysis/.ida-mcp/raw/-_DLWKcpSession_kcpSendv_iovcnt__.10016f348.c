// -[DLWKcpSession kcpSendv:iovcnt:] @ 0x10016f348 size=0xc4
signed __int64 __cdecl -[DLWKcpSession kcpSendv:iovcnt:](DLWKcpSession *self, SEL a2, const kcp_iovec *a3, int a4)
{
  IKCPCB *kcp; // x21
  DLWKcpSession *v5; // x19
  signed __int64 v6; // x20
  __int64 v7; // x21
  unsigned __int64 *p_var1; // x24
  __int64 v9; // x1
  unsigned int v10; // t1
  bool v11; // w23
  __int64 v13; // x0

  kcp = self->kcp;
  if ( !kcp )
    return 0;
  v5 = self;
  if ( (self->flags & 0x40) != 0 )
    return 0;
  if ( a4 < 1 )
  {
    v6 = 0;
    v11 = 0;
  }
  else
  {
    v6 = 0;
    v7 = (unsigned int)a4;
    p_var1 = &a3->var1;
    do
    {
      v9 = *(p_var1 - 1);
      v10 = *(_DWORD *)p_var1;
      p_var1 += 2;
      self = (DLWKcpSession *)ikcp_send(v5->kcp, v9, v10);
      v6 += (unsigned int)self & ~((int)self >> 31);
      --v7;
    }
    while ( v7 );
    kcp = v5->kcp;
    v11 = (_DWORD)self == -2;
  }
  v13 = sub_10016CE58(self);
  ikcp_update(kcp, v13);
  if ( v11 )
    v5->flags |= 0x20u;
  return v6;
}