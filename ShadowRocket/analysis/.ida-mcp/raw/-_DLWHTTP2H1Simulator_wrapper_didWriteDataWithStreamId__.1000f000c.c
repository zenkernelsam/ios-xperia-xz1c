// -[DLWHTTP2H1Simulator wrapper:didWriteDataWithStreamId:] @ 0x1000f000c
void __cdecl -[DLWHTTP2H1Simulator wrapper:didWriteDataWithStreamId:](DLWHTTP2H1Simulator *self, SEL a2, id a3, int a4)
{
  id v5; // x19
  DLWHTTP2H1SimulatorDelegate *v6; // x21

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
  if ( v6 )
    -[DLWHTTP2H1SimulatorDelegate simulator:didWriteDataWithStreamId:](
      v6,
      "simulator:didWriteDataWithStreamId:",
      self,
      objc_msgSend(v5, "streamId"));
  objc_release(v6);
  objc_release(v5);
}
