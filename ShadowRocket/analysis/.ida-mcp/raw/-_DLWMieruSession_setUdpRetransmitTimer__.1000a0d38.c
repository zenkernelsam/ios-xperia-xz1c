// -[DLWMieruSession setUdpRetransmitTimer:] @ 0x1000a0d38 size=0x14
void __cdecl -[DLWMieruSession setUdpRetransmitTimer:](DLWMieruSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_udpRetransmitTimer, a3);
}