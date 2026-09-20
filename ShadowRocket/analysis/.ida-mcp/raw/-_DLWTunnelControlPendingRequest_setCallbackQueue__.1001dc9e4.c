// -[DLWTunnelControlPendingRequest setCallbackQueue:] @ 0x1001dc9e4 size=0xc
void __cdecl -[DLWTunnelControlPendingRequest setCallbackQueue:](DLWTunnelControlPendingRequest *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_callbackQueue, a3);
}