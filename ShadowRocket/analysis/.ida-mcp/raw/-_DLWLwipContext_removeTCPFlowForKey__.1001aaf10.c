// -[DLWLwipContext removeTCPFlowForKey:] @ 0x1001aaf10
void __cdecl -[DLWLwipContext removeTCPFlowForKey:](
        DLWLwipContext *self,
        SEL a2,
        $F08F7EC4C389A89376F473094BC6C9F8 *a3)
{
  __int64 v3; // x29
  __int64 v4; // x30
  int v7; // w0
  unsigned int v8; // w8
  __int64 v9; // x20
  $309F233EA09E7FB57074B0F010A8812B *tcpFlowSet; // x0
  unsigned int tcpFlowLastRefresh; // w8
  unsigned __int128 v12; // [xsp+0h] [xbp-50h] BYREF
  __int64 v13; // [xsp+10h] [xbp-40h]
  __int64 v14; // [xsp+40h] [xbp-10h]
  __int64 v15; // [xsp+48h] [xbp-8h]

  if ( a3->var2 )
  {
    v14 = v3;
    v15 = v4;
    v12 = 0u;
    v7 = clock_gettime(_CLOCK_MONOTONIC, (timespec *)&v12);
    v8 = v12;
    if ( (unsigned int)v12 <= 1 )
      v8 = 1;
    if ( v7 )
      v9 = 1;
    else
      v9 = v8;
    os_unfair_lock_lock(&self->_tcpFlowLock);
    if ( !self->_tcpFlowTrackingEnabled )
      goto LABEL_16;
    tcpFlowSet = self->_tcpFlowSet;
    if ( !tcpFlowSet || !self->_tcpFlowSetHasEntries )
      goto LABEL_16;
    tcpFlowLastRefresh = self->_tcpFlowLastRefresh;
    if ( tcpFlowLastRefresh && (unsigned int)v9 - tcpFlowLastRefresh < 0x12D )
    {
      v12 = *(_OWORD *)&a3->var0;
      v13 = *(_QWORD *)&a3->var2;
      if ( !(unsigned int)sub_1001AAE78(tcpFlowSet, &v12, v9) )
        goto LABEL_16;
    }
    else
    {
      bzero(tcpFlowSet, 0x3000u);
      LODWORD(v9) = 0;
      self->_tcpFlowSetHasEntries = 0;
    }
    self->_tcpFlowLastRefresh = v9;
LABEL_16:
    os_unfair_lock_unlock(&self->_tcpFlowLock);
  }
}
