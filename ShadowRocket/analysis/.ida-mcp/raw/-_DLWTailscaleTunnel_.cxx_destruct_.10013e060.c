// -[DLWTailscaleTunnel .cxx_destruct] @ 0x10013e060 size=0x3c
void __cdecl -[DLWTailscaleTunnel .cxx_destruct](DLWTailscaleTunnel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_serverIdentifier, 0);
  objc_storeStrong((id *)&self->_routeState, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}