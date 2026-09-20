// -[DLWGroupTesterResult initWithConnectTime:responseTime:] @ 0x1001634cc
DLWGroupTesterResult *__cdecl -[DLWGroupTesterResult initWithConnectTime:responseTime:](
        DLWGroupTesterResult *self,
        SEL a2,
        double a3,
        double a4)
{
  DLWGroupTesterResult *v6; // x0
  DLWGroupTesterResult *v7; // x19
  double v8; // d0
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWGroupTesterResult;
  v6 = -[DLWGroupTesterResult init](&v10, "init");
  v7 = v6;
  if ( v6 )
  {
    v6->_tcpTime = a3 * 1000.0;
    v6->_ttfbTime = a4 * 1000.0;
    v6->_totalTime = a3 * 1000.0 + a4 * 1000.0;
    -[DLWGroupTesterResult scoreForOnce](v6, "scoreForOnce");
    v7->_score = v8;
  }
  return v7;
}
