// -[DLWHTTP2H1Simulator wrapperDidConnect:] @ 0x1000efcc8
void __cdecl -[DLWHTTP2H1Simulator wrapperDidConnect:](DLWHTTP2H1Simulator *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTP2H1SimulatorDelegate *v5; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
  if ( v5 )
    -[DLWHTTP2H1SimulatorDelegate simulator:didConnectStreamId:](
      v5,
      "simulator:didConnectStreamId:",
      self,
      objc_msgSend(v4, "streamId"));
  objc_release(v5);
  objc_release(v4);
}
