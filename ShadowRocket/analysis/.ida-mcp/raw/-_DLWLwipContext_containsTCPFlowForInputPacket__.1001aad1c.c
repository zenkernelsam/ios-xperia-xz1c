// -[DLWLwipContext containsTCPFlowForInputPacket:] @ 0x1001aad1c
bool __cdecl -[DLWLwipContext containsTCPFlowForInputPacket:](DLWLwipContext *self, SEL a2, id a3)
{
  id v4; // x19
  int v5; // w0
  unsigned int tv_sec; // w8
  __int64 v7; // x21
  $309F233EA09E7FB57074B0F010A8812B *tcpFlowSet; // x0
  unsigned int tcpFlowLastRefresh; // w8
  bool v10; // w22
  $309F233EA09E7FB57074B0F010A8812B *v11; // x0
  timespec v13; // [xsp+0h] [xbp-60h] BYREF
  __int64 v14; // [xsp+10h] [xbp-50h]
  timespec __tp; // [xsp+20h] [xbp-40h] BYREF
  __int64 v16; // [xsp+30h] [xbp-30h]
  char v17; // [xsp+3Fh] [xbp-21h] BYREF

  v4 = objc_retain(a3);
  __tp.tv_sec = 0;
  __tp.tv_nsec = 0;
  v5 = clock_gettime(_CLOCK_MONOTONIC, &__tp);
  tv_sec = __tp.tv_sec;
  if ( LODWORD(__tp.tv_sec) <= 1 )
    tv_sec = 1;
  if ( v5 )
    v7 = 1;
  else
    v7 = tv_sec;
  os_unfair_lock_lock(&self->_tcpFlowLock);
  if ( !self->_tcpFlowTrackingEnabled )
    goto LABEL_18;
  tcpFlowSet = self->_tcpFlowSet;
  if ( !tcpFlowSet || !self->_tcpFlowSetHasEntries )
    goto LABEL_18;
  tcpFlowLastRefresh = self->_tcpFlowLastRefresh;
  if ( !tcpFlowLastRefresh || (unsigned int)v7 - tcpFlowLastRefresh >= 0x12D )
  {
    bzero(tcpFlowSet, 0x3000u);
    self->_tcpFlowSetHasEntries = 0;
    self->_tcpFlowLastRefresh = 0;
LABEL_18:
    os_unfair_lock_unlock(&self->_tcpFlowLock);
    v10 = 0;
    goto LABEL_19;
  }
  os_unfair_lock_unlock(&self->_tcpFlowLock);
  v17 = 0;
  sub_1001AAB84(&__tp, v4, 0, &v17);
  v10 = 0;
  if ( (unsigned __int8)v16 == 1 )
  {
    os_unfair_lock_lock(&self->_tcpFlowLock);
    if ( self->_tcpFlowTrackingEnabled
      && (v11 = self->_tcpFlowSet) != 0
      && self->_tcpFlowSetHasEntries
      && (v13 = __tp, v14 = v16, (unsigned int)sub_1001AAE78(v11, &v13, v7)) )
    {
      self->_tcpFlowLastRefresh = v7;
      v10 = 1;
    }
    else
    {
      v10 = 0;
    }
    os_unfair_lock_unlock(&self->_tcpFlowLock);
  }
LABEL_19:
  objc_release(v4);
  return v10;
}
