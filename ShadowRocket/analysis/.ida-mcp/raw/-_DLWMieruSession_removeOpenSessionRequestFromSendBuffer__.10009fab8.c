// -[DLWMieruSession removeOpenSessionRequestFromSendBuffer:] @ 0x10009fab8 size=0x94
void __cdecl -[DLWMieruSession removeOpenSessionRequestFromSendBuffer:](DLWMieruSession *self, SEL a2, id a3)
{
  void *v4; // x20
  NSNumber *v5; // x21

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "sendBuffer"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  objc_msgSend(v4, "removeObjectForKey:", v5);
  objc_release(v5);
  objc_release(v4);
  if ( -[DLWMieruSession hasPendingUdpRetransmitPackets](self, "hasPendingUdpRetransmitPackets") )
    -[DLWMieruSession scheduleUdpRetransmitTimer](self, "scheduleUdpRetransmitTimer");
  else
    -[DLWMieruSession stopUdpRetransmitTimer](self, "stopUdpRetransmitTimer");
}