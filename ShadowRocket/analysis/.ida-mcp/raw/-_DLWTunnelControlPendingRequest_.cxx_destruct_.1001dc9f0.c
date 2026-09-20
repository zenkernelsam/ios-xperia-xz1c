// -[DLWTunnelControlPendingRequest .cxx_destruct] @ 0x1001dc9f0 size=0x30
void __cdecl -[DLWTunnelControlPendingRequest .cxx_destruct](DLWTunnelControlPendingRequest *self, SEL a2)
{
  objc_storeStrong((id *)&self->_callbackQueue, 0);
  objc_storeStrong(&self->_completion, 0);
}