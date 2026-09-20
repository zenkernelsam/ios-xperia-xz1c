// -[DLWHTTP2H1Simulator connectStream:toHost:port:] @ 0x1000eea98
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2H1Simulator connectStream:toHost:port:](
        DLWHTTP2H1Simulator *self,
        SEL a2,
        int a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x23
  __int64 v6; // x20
  id v8; // x19
  NSMutableDictionary *v9; // x22
  void *v10; // x24
  unsigned __int64 v11; // x25
  NSMutableArray *v12; // x22
  void *v13; // x24
  NSMutableArray *v14; // x24
  NSError *v15; // x22
  NSMutableArray *v16; // x24
  NSDictionary *v17; // x23
  DLWHTTP2H1SimulatorDelegate *v18; // x0
  DLWHTTP2H1SimulatorDelegate *v19; // x23
  NSMutableDictionary *v20; // x23
  NSNumber *v21; // x24
  DLWHTTP2H1ConnectionWrapper *v22; // x22
  OS_dispatch_queue *v23; // x24
  NSNumber *v24; // x25
  DLWServer *v25; // x23
  id v26; // x23
  NSMutableDictionary *v27; // x23
  NSNumber *v28; // x24
  DLWHTTP2H1SimulatorDelegate *v29; // x0
  NSErrorUserInfoKey v30; // [xsp+8h] [xbp-58h] BYREF
  const __CFString *v31; // [xsp+10h] [xbp-50h] BYREF

  v5 = a5;
  v6 = *(_QWORD *)&a3;
  v8 = objc_retain(a4);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
  v10 = -[NSMutableDictionary count](v9, "count");
  v11 = -[DLWHTTP2H1Simulator maxConnections](self, "maxConnections");
  objc_release(v9);
  if ( (unsigned __int64)v10 >= v11 )
  {
    v30 = NSLocalizedDescriptionKey;
    v31 = CFSTR("Max connections reached");
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              &v31,
              &v30,
              1));
    v15 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              CFSTR("DLWHTTP2H1Simulator"),
              1,
              v17));
    objc_release(v17);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
    v19 = v18;
    if ( v18 )
      -[DLWHTTP2H1SimulatorDelegate simulator:didCloseStreamId:error:](
        v18,
        "simulator:didCloseStreamId:error:",
        self,
        v6,
        v15);
  }
  else
  {
    while ( 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections"));
      v13 = -[NSMutableArray count](v12, "count");
      objc_release(v12);
      if ( !v13 )
        break;
      v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections"));
      v15 = objc_retainAutoreleasedReturnValue(-[NSMutableArray lastObject](v14, "lastObject"));
      objc_release(v14);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections"));
      -[NSMutableArray removeLastObject](v16, "removeLastObject");
      objc_release(v16);
      if ( (unsigned int)-[NSError isConnected](v15, "isConnected")
        && !(unsigned int)-[NSError isClosed](v15, "isClosed") )
      {
        if ( v15 )
        {
          -[NSError resetForStream:](v15, "resetForStream:", v6);
          -[NSError setDelegate:](v15, "setDelegate:", self);
          v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
          v21 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v6));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v20, "setObject:forKeyedSubscript:", v15, v21);
          objc_release(v21);
          objc_release(v20);
          if ( -[DLWHTTP2H1Simulator readSuspended](self, "readSuspended") )
            -[NSError suspendReading](v15, "suspendReading");
          else
            -[NSError resumeReading](v15, "resumeReading");
          v29 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
          v19 = v29;
          if ( v29 )
            -[DLWHTTP2H1SimulatorDelegate simulator:didConnectStreamId:](v29, "simulator:didConnectStreamId:", self, v6);
          goto LABEL_13;
        }
        break;
      }
      -[NSError close](v15, "close");
      objc_release(v15);
    }
    v22 = objc_alloc(&OBJC_CLASS___DLWHTTP2H1ConnectionWrapper);
    v23 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator queue](self, "queue"));
    v24 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator uuid](self, "uuid"));
    v15 = -[DLWHTTP2H1ConnectionWrapper initWithStreamId:queue:uuid:](v22, "initWithStreamId:queue:uuid:", v6, v23, v24);
    objc_release(v24);
    objc_release(v23);
    -[NSError setHost:](v15, "setHost:", v8);
    -[NSError setPort:](v15, "setPort:", v5);
    v25 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator server](self, "server"));
    -[NSError setServer:](v15, "setServer:", v25);
    objc_release(v25);
    v26 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator group](self, "group"));
    -[NSError setGroup:](v15, "setGroup:", v26);
    objc_release(v26);
    -[NSError setDelegate:](v15, "setDelegate:", self);
    v27 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
    v28 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v6));
    -[NSMutableDictionary setObject:forKeyedSubscript:](v27, "setObject:forKeyedSubscript:", v15, v28);
    objc_release(v28);
    objc_release(v27);
    if ( ((unsigned int)-[NSError connect](v15, "connect") & 1) != 0 )
      goto LABEL_14;
    v19 = objc_retainAutoreleasedReturnValue(-[NSError error](v15, "error"));
    -[DLWHTTP2H1Simulator handleConnectionError:forStream:](self, "handleConnectionError:forStream:", v19, v6);
  }
LABEL_13:
  objc_release(v19);
LABEL_14:
  objc_release(v15);
  objc_release(v8);
}
