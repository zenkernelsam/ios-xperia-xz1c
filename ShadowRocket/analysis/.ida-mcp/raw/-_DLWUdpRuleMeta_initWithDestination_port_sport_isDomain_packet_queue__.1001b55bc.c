// -[DLWUdpRuleMeta initWithDestination:port:sport:isDomain:packet:queue:] @ 0x1001b55bc
DLWUdpRuleMeta *__cdecl -[DLWUdpRuleMeta initWithDestination:port:sport:isDomain:packet:queue:](
        DLWUdpRuleMeta *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned __int16 a5,
        bool a6,
        id a7,
        id a8)
{
  _BOOL4 v10; // w22
  id v15; // x19
  id v16; // x21
  id v17; // x25
  DLWUdpRuleMeta *v18; // x0
  DLWUdpRuleMeta *v19; // x27
  NSString *protocol; // x0
  __int64 v21; // x8
  objc_super v23; // [xsp+0h] [xbp-60h] BYREF

  v10 = a6;
  v15 = objc_retain(a3);
  v16 = objc_retain(a7);
  v17 = objc_retain(a8);
  v23.receiver = self;
  v23.super_class = (Class)&OBJC_CLASS___DLWUdpRuleMeta;
  v18 = -[DLWUdpRuleMeta init](&v23, "init");
  v19 = v18;
  if ( v18 )
  {
    protocol = v18->_protocol;
    v19->_protocol = (NSString *)CFSTR("UDP");
    objc_release(protocol);
    objc_storeStrong((id *)&v19->_host, a3);
    v19->_port = a4;
    objc_storeStrong((id *)&v19->_packet, a7);
    objc_storeStrong((id *)&v19->_queue, a8);
    v19->_isDomain = v10;
    v19->_sport = a5;
    v21 = 16;
    if ( v10 )
      v21 = 48;
    objc_storeStrong((id *)((char *)&v19->super.isa + v21), a3);
  }
  objc_release(v17);
  objc_release(v16);
  objc_release(v15);
  return v19;
}
