// -[DLWLwipContext isTCPFlowTrackingEnabled] @ 0x1001aa150
bool __cdecl -[DLWLwipContext isTCPFlowTrackingEnabled](DLWLwipContext *self, SEL a2)
{
  bool tcpFlowTrackingEnabled; // w20

  os_unfair_lock_lock(&self->_tcpFlowLock);
  tcpFlowTrackingEnabled = self->_tcpFlowTrackingEnabled;
  os_unfair_lock_unlock(&self->_tcpFlowLock);
  return tcpFlowTrackingEnabled;
}
