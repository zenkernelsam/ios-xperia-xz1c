// -[DLWHTTP2H1Simulator wrapper:didReceiveHeaders:statusCode:] @ 0x1000efb98
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2H1Simulator wrapper:didReceiveHeaders:statusCode:](
        DLWHTTP2H1Simulator *self,
        SEL a2,
        id a3,
        id a4,
        int a5)
{
  __int64 v5; // x20
  id v8; // x19
  id v9; // x21
  DLWHTTP2H1SimulatorDelegate *v10; // x23

  v5 = *(_QWORD *)&a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
  if ( v10 )
    -[DLWHTTP2H1SimulatorDelegate simulator:didReceiveHeaders:statusCode:forStreamId:](
      v10,
      "simulator:didReceiveHeaders:statusCode:forStreamId:",
      self,
      v9,
      v5,
      objc_msgSend(v8, "streamId"));
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
