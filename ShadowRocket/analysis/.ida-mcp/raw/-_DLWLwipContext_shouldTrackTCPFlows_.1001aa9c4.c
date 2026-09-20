// -[DLWLwipContext shouldTrackTCPFlows] @ 0x1001aa9c4
bool __cdecl -[DLWLwipContext shouldTrackTCPFlows](DLWLwipContext *self, SEL a2)
{
  bool v3; // w20

  os_unfair_lock_lock(&self->_tcpFlowLock);
  v3 = self->_tcpFlowTrackingEnabled && self->_tcpFlowSet != 0;
  os_unfair_lock_unlock(&self->_tcpFlowLock);
  return v3;
}
