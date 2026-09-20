// -[DLWTestStream start] @ 0x10005206c
void __cdecl -[DLWTestStream start](DLWTestStream *self, SEL a2)
{
  double v3; // d0
  DLWGroupManager *v4; // x20
  DLWBackend *v5; // x20

  -[DLWTestStream timeout](self, "timeout");
  if ( v3 == 0.0 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
    -[DLWTestStream setTimeout:](self, "setTimeout:", (double)-[DLWGroupManager timeout](v4, "timeout"));
    objc_release(v4);
  }
  -[DLWTestStream startTimer](self, "startTimer");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  objc_release(v5);
  if ( v5 )
    -[DLWTestStream testProxy](self, "testProxy");
  else
    -[DLWTestStream testDirect](self, "testDirect");
}
