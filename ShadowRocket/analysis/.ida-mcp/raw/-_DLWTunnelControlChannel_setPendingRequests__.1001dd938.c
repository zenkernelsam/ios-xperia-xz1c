// -[DLWTunnelControlChannel setPendingRequests:] @ 0x1001dd938 size=0xc
void __cdecl -[DLWTunnelControlChannel setPendingRequests:](DLWTunnelControlChannel *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendingRequests, a3);
}