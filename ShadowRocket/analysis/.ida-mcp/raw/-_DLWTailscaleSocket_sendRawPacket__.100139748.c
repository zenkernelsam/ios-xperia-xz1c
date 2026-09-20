// -[DLWTailscaleSocket sendRawPacket:] @ 0x100139748
void __cdecl -[DLWTailscaleSocket sendRawPacket:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  tailscale_client *tc; // x0
  uint8x8_t v6; // d0
  int8x8_t v7; // d0
  NSMutableArray *v8; // x20
  __int64 v9; // x0
  __int64 v10; // x21
  unsigned __int8 v11; // [xsp+17h] [xbp-39h] BYREF
  _QWORD v12[2]; // [xsp+18h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  if ( !self->_sessionDealloc )
  {
    if ( !self->_sessionStarted )
      -[DLWTailscaleSocket connect](self, "connect");
    -[DLWTailscaleSocket noteDemandTunnelTrafficActivity](self, "noteDemandTunnelTrafficActivity");
    -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    if ( self->_routeRefreshRequired )
    {
      -[DLWTailscaleSocket appendOnDemandRequest:](self, "appendOnDemandRequest:", v4);
      goto LABEL_19;
    }
    tc = self->_tc;
    if ( !tc || (unsigned int)tailscale_client_get_state(tc) != 4 )
      goto LABEL_18;
    v12[0] = 0;
    v12[1] = 0;
    v11 = 0;
    if ( !-[DLWTailscaleSocket extractDestinationFromPacket:address:isV6:](
            self,
            "extractDestinationFromPacket:address:isV6:",
            v4,
            v12,
            &v11) )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
      -[NSMutableArray addObject:](v8, "addObject:", v4);
LABEL_13:
      objc_release(v8);
      goto LABEL_19;
    }
    v6.i32[0] = v12[0];
    v7 = (int8x8_t)vmovl_u8(v6).u64[0];
    if ( vuzp1_s8(v7, v7).u32[0] == 1684300900 && (v11 & 1) == 0 )
    {
      -[DLWTailscaleSocket handleQuad100DNSPacket:](self, "handleQuad100DNSPacket:", v4);
      goto LABEL_19;
    }
    if ( !-[DLWTailscaleSocket ensureTunnelForDestination:isV6:](self, "ensureTunnelForDestination:isV6:", v12, v11)
      || !-[DLWTailscaleSocket wireGuardSessionReadyForDestination:isV6:](
            self,
            "wireGuardSessionReadyForDestination:isV6:",
            v12,
            v11) )
    {
LABEL_18:
      -[DLWTailscaleSocket appendPendingRawPacket:](self, "appendPendingRawPacket:", v4);
      goto LABEL_19;
    }
    v9 = tailscale_client_send_ip(
           self->_tc,
           objc_msgSend(objc_retainAutorelease(v4), "bytes"),
           objc_msgSend(v4, "length"));
    if ( (_DWORD)v9 == -6 )
    {
      -[DLWTailscaleSocket wireGuardSessionReadyForDestination:isV6:](
        self,
        "wireGuardSessionReadyForDestination:isV6:",
        v12,
        v11);
      goto LABEL_18;
    }
    v10 = v9;
    if ( (v9 & 0x80000000) != 0 && byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[NSMutableArray log:format:](v8, "log:format:", 0, CFSTR("tailscale: send_ip failed %d"), v10);
      goto LABEL_13;
    }
  }
LABEL_19:
  objc_release(v4);
}
