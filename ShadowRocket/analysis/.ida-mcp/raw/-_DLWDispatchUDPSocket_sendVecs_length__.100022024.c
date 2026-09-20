// -[DLWDispatchUDPSocket sendVecs:length:] @ 0x100022024 size=0x3c
signed __int64 __cdecl -[DLWDispatchUDPSocket sendVecs:length:](DLWDispatchUDPSocket *self, SEL a2, iovec *a3, int a4)
{
  msghdr v5; // [xsp+0h] [xbp-30h] BYREF

  *(_OWORD *)&v5.msg_control = 0u;
  *(_OWORD *)&v5.msg_name = 0u;
  v5.msg_iov = a3;
  *(_QWORD *)&v5.msg_iovlen = (unsigned int)a4;
  return sendmsg(self->socketFD, &v5, 128);
}