// -[DLWLwipContext clearTCPFlows] @ 0x1001aaff0
void __cdecl -[DLWLwipContext clearTCPFlows](DLWLwipContext *self, SEL a2)
{
  $309F233EA09E7FB57074B0F010A8812B *tcpFlowSet; // x0

  os_unfair_lock_lock(&self->_tcpFlowLock);
  tcpFlowSet = self->_tcpFlowSet;
  if ( tcpFlowSet )
    bzero(tcpFlowSet, 0x3000u);
  self->_tcpFlowSetHasEntries = 0;
  self->_tcpFlowLastRefresh = 0;
  os_unfair_lock_unlock(&self->_tcpFlowLock);
}
