// -[DLWDispatchUDPSocket sendMessage:] @ 0x100022060 size=0x10
signed __int64 __cdecl -[DLWDispatchUDPSocket sendMessage:](DLWDispatchUDPSocket *self, SEL a2, const msghdr *a3)
{
  return sendmsg(self->socketFD, a3, 128);
}