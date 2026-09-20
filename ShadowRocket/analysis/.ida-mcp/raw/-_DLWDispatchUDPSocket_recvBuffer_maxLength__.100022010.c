// -[DLWDispatchUDPSocket recvBuffer:maxLength:] @ 0x100022010 size=0x14
signed __int64 __cdecl -[DLWDispatchUDPSocket recvBuffer:maxLength:](
        DLWDispatchUDPSocket *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4)
{
  return recv(self->socketFD, a3, a4, 0);
}