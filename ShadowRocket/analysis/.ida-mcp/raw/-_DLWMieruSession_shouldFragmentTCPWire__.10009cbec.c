// -[DLWMieruSession shouldFragmentTCPWire:] @ 0x10009cbec size=0x8c
bool __cdecl -[DLWMieruSession shouldFragmentTCPWire:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  bool v5; // w21
  DLWMieruTrafficPattern *v6; // x20

  v4 = objc_retain(a3);
  if ( -[DLWMieruSession udpTransport](self, "udpTransport") )
  {
    v5 = 0;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPattern](self, "trafficPattern"));
    if ( -[DLWMieruTrafficPattern tcpFragmentEnabled](v6, "tcpFragmentEnabled") )
      v5 = (unsigned __int64)objc_msgSend(v4, "length") > 1;
    else
      v5 = 0;
    objc_release(v6);
  }
  objc_release(v4);
  return v5;
}