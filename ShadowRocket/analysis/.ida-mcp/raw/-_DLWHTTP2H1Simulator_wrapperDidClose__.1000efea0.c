// -[DLWHTTP2H1Simulator wrapperDidClose:] @ 0x1000efea0
void __cdecl -[DLWHTTP2H1Simulator wrapperDidClose:](DLWHTTP2H1Simulator *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  NSMutableDictionary *v6; // x21
  NSNumber *v7; // x22
  NSMutableSet *v8; // x21
  NSNumber *v9; // x22
  void *v10; // x22
  void *v11; // x23

  v4 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v4, "isIdle") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections"));
    -[NSMutableArray removeObject:](v5, "removeObject:", v4);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
    v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "streamId")));
    -[NSMutableDictionary removeObjectForKey:](v6, "removeObjectForKey:", v7);
    objc_release(v7);
    objc_release(v6);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator pendingRequests](self, "pendingRequests"));
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v4, "streamId")));
    -[NSMutableSet removeObject:](v8, "removeObject:", v9);
    objc_release(v9);
    objc_release(v8);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
    if ( v5 )
    {
      v10 = objc_msgSend(v4, "streamId");
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "error"));
      -[NSMutableArray simulator:didCloseStreamId:error:](v5, "simulator:didCloseStreamId:error:", self, v10, v11);
      objc_release(v11);
    }
  }
  objc_release(v5);
  objc_release(v4);
}
