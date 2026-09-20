// -[DLWMieruTrafficPattern init] @ 0x1000c431c
DLWMieruTrafficPattern *__cdecl -[DLWMieruTrafficPattern init](DLWMieruTrafficPattern *self, SEL a2)
{
  DLWMieruTrafficPattern *v2; // x0
  DLWMieruTrafficPattern *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMieruTrafficPattern;
  v2 = -[DLWMieruTrafficPattern init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    v2->_nonceType = -1;
    v2->_nonceApplyToAllUDPPackets = 0;
    *(_OWORD *)&v2->_nonceMinLength = xmmword_10055F4D0;
    objc_storeStrong((id *)&v2->_nonceCustomPrefixes, __NSArray0__);
  }
  return v3;
}
