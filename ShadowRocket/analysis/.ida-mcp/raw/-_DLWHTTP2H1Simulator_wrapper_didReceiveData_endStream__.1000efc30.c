// -[DLWHTTP2H1Simulator wrapper:didReceiveData:endStream:] @ 0x1000efc30
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2H1Simulator wrapper:didReceiveData:endStream:](
        DLWHTTP2H1Simulator *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  _BOOL8 v5; // x20
  id v8; // x19
  id v9; // x21
  DLWHTTP2H1SimulatorDelegate *v10; // x23

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
  if ( v10 )
    -[DLWHTTP2H1SimulatorDelegate simulator:didReceiveData:forStreamId:endStream:](
      v10,
      "simulator:didReceiveData:forStreamId:endStream:",
      self,
      v9,
      objc_msgSend(v8, "streamId"),
      v5);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
