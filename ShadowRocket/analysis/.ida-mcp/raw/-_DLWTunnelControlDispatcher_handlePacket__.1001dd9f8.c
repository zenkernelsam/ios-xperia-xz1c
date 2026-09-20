// -[DLWTunnelControlDispatcher handlePacket:] @ 0x1001dd9f8 size=0x170
bool __cdecl -[DLWTunnelControlDispatcher handlePacket:](DLWTunnelControlDispatcher *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x22
  DLWTunnelControlMessage *v6; // x20
  id v7; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "udpPayload"));
  v6 = objc_retainAutoreleasedReturnValue(+[DLWTunnelControlMessage messageWithData:](&OBJC_CLASS___DLWTunnelControlMessage, "messageWithData:", v5));
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(
           +[DLWTunnelControlMessage actionFromMessage:](
             &OBJC_CLASS___DLWTunnelControlMessage,
             "actionFromMessage:",
             v6));
    if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("stats.read")) )
    {
      -[DLWTunnelControlDispatcher handleStatsRequest:packet:](self, "handleStatsRequest:packet:", v6, v4);
    }
    else if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("group.read")) )
    {
      -[DLWTunnelControlDispatcher handleGroupRequest:packet:](self, "handleGroupRequest:packet:", v6, v4);
    }
    else if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("tsnet.read")) )
    {
      -[DLWTunnelControlDispatcher handleTailscaleRequest:packet:](self, "handleTailscaleRequest:packet:", v6, v4);
    }
    else if ( (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("dns.lookup")) )
    {
      -[DLWTunnelControlDispatcher handleDNSLookupRequest:packet:](self, "handleDNSLookupRequest:packet:", v6, v4);
    }
    else
    {
      -[DLWTunnelControlDispatcher writeResponsePayload:error:request:packet:](
        self,
        "writeResponsePayload:error:request:packet:",
        0,
        CFSTR("unsupported action"),
        v6,
        v4);
    }
    objc_release(v7);
  }
  objc_release(v6);
  objc_release(v4);
  return 1;
}