// -[DLWHTTP2H1Simulator closeStream:] @ 0x1000ee8fc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2H1Simulator closeStream:](DLWHTTP2H1Simulator *self, SEL a2, int a3)
{
  __int64 v3; // x20
  NSMutableDictionary *v5; // x22
  NSNumber *v6; // x23
  void *v7; // x19
  NSMutableDictionary *v8; // x22
  NSNumber *v9; // x23
  NSMutableSet *v10; // x22
  NSNumber *v11; // x20
  NSMutableSet *v12; // x22
  NSNumber *v13; // x23
  DLWHTTP2H1SimulatorDelegate *v14; // x0

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v6));
  objc_release(v6);
  objc_release(v5);
  if ( v7 )
  {
    objc_msgSend(v7, "close");
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
    -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v9);
    objc_release(v9);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator pendingRequests](self, "pendingRequests"));
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
    -[NSMutableSet removeObject:](v10, "removeObject:", v11);
    objc_release(v11);
  }
  else
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator pendingRequests](self, "pendingRequests"));
    v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v3));
    -[NSMutableSet removeObject:](v12, "removeObject:", v13);
    objc_release(v13);
    objc_release(v12);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
    v10 = (NSMutableSet *)v14;
    if ( v14 )
      -[DLWHTTP2H1SimulatorDelegate simulator:didCloseStreamId:error:](
        v14,
        "simulator:didCloseStreamId:error:",
        self,
        v3,
        0);
  }
  objc_release(v10);
  objc_release(v7);
}
