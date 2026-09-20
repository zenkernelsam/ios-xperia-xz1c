// -[DLWPacketTunnelProvider .cxx_destruct] @ 0x10018b6f0 size=0xb8
void __cdecl -[DLWPacketTunnelProvider .cxx_destruct](DLWPacketTunnelProvider *self, SEL a2)
{
  objc_storeStrong((id *)&self->_tunnelStartTimeoutTimer, 0);
  objc_storeStrong((id *)&self->_interfaceChangeActionsTimer, 0);
  objc_storeStrong((id *)&self->_interfaceChangeTimer, 0);
  objc_storeStrong((id *)&self->_interfaceReadyTimer, 0);
  objc_storeStrong(&self->_packetsHandler, 0);
  objc_storeStrong(&self->_packetObjectsHandler, 0);
  objc_storeStrong(&self->_pendingStartCompletion, 0);
  objc_storeStrong((id *)&self->_controlDispatcher, 0);
}