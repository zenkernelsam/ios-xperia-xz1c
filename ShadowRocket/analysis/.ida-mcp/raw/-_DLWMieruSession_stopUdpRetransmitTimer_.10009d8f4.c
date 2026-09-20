// -[DLWMieruSession stopUdpRetransmitTimer] @ 0x10009d8f4 size=0x4c
void __cdecl -[DLWMieruSession stopUdpRetransmitTimer](DLWMieruSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpRetransmitTimer](self, "udpRetransmitTimer"));
  -[DLWDispatchTimer stop](v3, "stop");
  objc_release(v3);
  -[DLWMieruSession setUdpRetransmitTimer:](self, "setUdpRetransmitTimer:", 0);
  -[DLWMieruSession setUdpRetransmitScheduledFireTime:](self, "setUdpRetransmitScheduledFireTime:", 0.0);
}