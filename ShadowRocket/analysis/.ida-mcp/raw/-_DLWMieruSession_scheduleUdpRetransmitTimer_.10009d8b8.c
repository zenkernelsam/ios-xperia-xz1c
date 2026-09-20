// -[DLWMieruSession scheduleUdpRetransmitTimer] @ 0x10009d8b8 size=0x3c
void __cdecl -[DLWMieruSession scheduleUdpRetransmitTimer](DLWMieruSession *self, SEL a2)
{
  double v3; // d0

  -[DLWMieruSession nextUdpRetransmitFireTime](self, "nextUdpRetransmitFireTime");
  if ( v3 <= 0.0 )
    -[DLWMieruSession stopUdpRetransmitTimer](self, "stopUdpRetransmitTimer");
  else
    -[DLWMieruSession scheduleUdpRetransmitTimerAtTime:allowLater:](
      self,
      "scheduleUdpRetransmitTimerAtTime:allowLater:",
      1);
}