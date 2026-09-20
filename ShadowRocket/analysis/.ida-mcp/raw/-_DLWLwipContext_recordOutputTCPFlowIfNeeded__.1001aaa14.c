// -[DLWLwipContext recordOutputTCPFlowIfNeeded:] @ 0x1001aaa14
void __cdecl -[DLWLwipContext recordOutputTCPFlowIfNeeded:](DLWLwipContext *self, SEL a2, id a3)
{
  id v4; // x19
  int v5; // w0
  int tv_sec; // w8
  unsigned int v7; // w21
  $309F233EA09E7FB57074B0F010A8812B *tcpFlowSet; // x0
  unsigned int tcpFlowLastRefresh; // w8
  unsigned __int64 v10; // x8
  unsigned int v11; // w10
  __int64 v12; // x11
  __int64 v13; // x12
  $6A62C185A4D2045C0BA5E18B70292D31 *v14; // x14
  unsigned int var2; // w16
  unsigned int v16; // w16
  bool v17; // cf
  unsigned __int64 v18; // [xsp+8h] [xbp-48h] BYREF
  unsigned __int64 v19; // [xsp+10h] [xbp-40h]
  char v20; // [xsp+18h] [xbp-38h]
  timespec __tp; // [xsp+20h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  if ( -[DLWLwipContext shouldTrackTCPFlows](self, "shouldTrackTCPFlows") )
  {
    sub_1001AAB84(&v18, v4, 1, 0);
    if ( v20 == 1 )
    {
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
      if ( self->_tcpFlowTrackingEnabled )
      {
        tcpFlowSet = self->_tcpFlowSet;
        if ( tcpFlowSet )
        {
          if ( !self->_tcpFlowSetHasEntries
            || (tcpFlowLastRefresh = self->_tcpFlowLastRefresh) != 0 && v7 - tcpFlowLastRefresh <= 0x12C
            || (bzero(tcpFlowSet, 0x3000u), self->_tcpFlowLastRefresh = 0, (tcpFlowSet = self->_tcpFlowSet) != 0) )
          {
            v10 = v19;
            v11 = 0;
            v12 = 0;
            v13 = v18 & 0x1FF;
            while ( 1 )
            {
              v14 = &tcpFlowSet->var0[((_WORD)v18 + (_WORD)v12) & 0x1FF];
              var2 = v14->var2;
              if ( !var2 )
                break;
              v16 = v7 - var2;
              if ( v16 > 0x12C || (v14->var3 & 1) != 0 || v14->var0 == v18 && v14->var1 == v19 )
                break;
              v17 = v16 >= v11;
              if ( v16 > v11 )
                v11 = v16;
              if ( v17 )
                v13 = ((_WORD)v18 + (_WORD)v12) & 0x1FF;
              if ( ++v12 == 8 )
              {
                v14 = &tcpFlowSet->var0[v13];
                break;
              }
            }
            v14->var0 = v18;
            v14->var1 = v10;
            v14->var2 = v7;
            v14->var3 = 0;
          }
          self->_tcpFlowSetHasEntries = 1;
          self->_tcpFlowLastRefresh = v7;
        }
      }
      os_unfair_lock_unlock(&self->_tcpFlowLock);
    }
  }
  objc_release(v4);
}
