// -[DLWHTTP2H1Simulator wrapperDidCompleteResponse:] @ 0x1000efd34
void __cdecl -[DLWHTTP2H1Simulator wrapperDidCompleteResponse:](DLWHTTP2H1Simulator *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  NSMutableDictionary *v6; // x22
  NSNumber *v7; // x23
  NSMutableSet *v8; // x22
  NSNumber *v9; // x23
  DLWHTTP2H1SimulatorDelegate *v10; // x0
  DLWHTTP2H1SimulatorDelegate *v11; // x22
  NSMutableArray *v12; // x20

  v4 = objc_retain(a3);
  v5 = objc_msgSend(v4, "streamId");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
  -[NSMutableDictionary removeObjectForKey:](v6, "removeObjectForKey:", v7);
  objc_release(v7);
  objc_release(v6);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator pendingRequests](self, "pendingRequests"));
  v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
  -[NSMutableSet removeObject:](v8, "removeObject:", v9);
  objc_release(v9);
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
  v11 = v10;
  if ( v10 )
    -[DLWHTTP2H1SimulatorDelegate simulator:didCloseStreamId:error:](
      v10,
      "simulator:didCloseStreamId:error:",
      self,
      v5,
      0);
  if ( (unsigned int)objc_msgSend(v4, "keepAlive")
    && (unsigned int)objc_msgSend(v4, "isConnected")
    && ((unsigned int)objc_msgSend(v4, "isClosed") & 1) == 0 )
  {
    objc_msgSend(v4, "setIsIdle:", 1);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections"));
    -[NSMutableArray addObject:](v12, "addObject:", v4);
    objc_release(v12);
  }
  else
  {
    objc_msgSend(v4, "close");
  }
  objc_release(v11);
  objc_release(v4);
}
