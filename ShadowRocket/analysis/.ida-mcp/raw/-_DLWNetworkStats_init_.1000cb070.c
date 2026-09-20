// -[DLWNetworkStats init] @ 0x1000cb070
DLWNetworkStats *__cdecl -[DLWNetworkStats init](DLWNetworkStats *self, SEL a2)
{
  DLWNetworkStats *v2; // x19
  NSDate *v3; // x20
  double v4; // d0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWNetworkStats;
  v2 = -[DLWNetworkStats init](&v6, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
    -[NSDate timeIntervalSince1970](v3, "timeIntervalSince1970");
    v2->_startTime = v4;
    objc_release(v3);
  }
  return v2;
}
