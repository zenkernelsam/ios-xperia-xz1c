// -[DLWLwipContext setTcpFlowTrackingEnabled:] @ 0x1001aa184
void __cdecl -[DLWLwipContext setTcpFlowTrackingEnabled:](DLWLwipContext *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w21
  $309F233EA09E7FB57074B0F010A8812B *tcpFlowSet; // x20
  $309F233EA09E7FB57074B0F010A8812B *v6; // x0

  v3 = a3;
  os_unfair_lock_lock(&self->_tcpFlowLock);
  if ( self->_tcpFlowTrackingEnabled == v3 )
  {
    os_unfair_lock_unlock(&self->_tcpFlowLock);
    return;
  }
  self->_tcpFlowTrackingEnabled = v3;
  tcpFlowSet = self->_tcpFlowSet;
  if ( !v3 )
  {
    self->_tcpFlowSet = 0;
LABEL_8:
    self->_tcpFlowSetHasEntries = 0;
    self->_tcpFlowLastRefresh = 0;
    goto LABEL_9;
  }
  if ( !tcpFlowSet )
  {
    v6 = ($309F233EA09E7FB57074B0F010A8812B *)calloc(1u, 0x3000u);
    self->_tcpFlowSet = v6;
    if ( !v6 )
    {
      tcpFlowSet = 0;
      self->_tcpFlowTrackingEnabled = 0;
      goto LABEL_8;
    }
  }
  tcpFlowSet = 0;
LABEL_9:
  os_unfair_lock_unlock(&self->_tcpFlowLock);
  free(tcpFlowSet);
}
