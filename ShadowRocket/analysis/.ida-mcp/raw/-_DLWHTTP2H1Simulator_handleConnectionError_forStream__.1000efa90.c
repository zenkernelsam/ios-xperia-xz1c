// -[DLWHTTP2H1Simulator handleConnectionError:forStream:] @ 0x1000efa90
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2H1Simulator handleConnectionError:forStream:](DLWHTTP2H1Simulator *self, SEL a2, id a3, int a4)
{
  __int64 v4; // x20
  id v6; // x19
  NSMutableDictionary *v7; // x22
  NSNumber *v8; // x23
  NSMutableSet *v9; // x22
  NSNumber *v10; // x23
  DLWHTTP2H1SimulatorDelegate *v11; // x0
  DLWHTTP2H1SimulatorDelegate *v12; // x22

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v4));
  -[NSMutableDictionary removeObjectForKey:](v7, "removeObjectForKey:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator pendingRequests](self, "pendingRequests"));
  v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v4));
  -[NSMutableSet removeObject:](v9, "removeObject:", v10);
  objc_release(v10);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
  v12 = v11;
  if ( v11 )
    -[DLWHTTP2H1SimulatorDelegate simulator:didCloseStreamId:error:](
      v11,
      "simulator:didCloseStreamId:error:",
      self,
      v4,
      v6);
  objc_release(v12);
  objc_release(v6);
}
