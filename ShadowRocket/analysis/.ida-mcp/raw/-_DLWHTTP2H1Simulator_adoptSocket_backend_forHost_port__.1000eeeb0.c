// -[DLWHTTP2H1Simulator adoptSocket:backend:forHost:port:] @ 0x1000eeeb0 size=0x1ac
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2H1Simulator adoptSocket:backend:forHost:port:](
        DLWHTTP2H1Simulator *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        unsigned __int16 a6)
{
  __int64 v6; // x23
  id v10; // x25
  id v11; // x21
  id v12; // x22
  DLWHTTP2H1ConnectionWrapper *v13; // x20
  OS_dispatch_queue *v14; // x24
  NSNumber *v15; // x26
  DLWHTTP2H1ConnectionWrapper *v16; // x20
  DLWServer *v17; // x23
  id v18; // x23
  NSMutableArray *v19; // x19

  v6 = a6;
  v10 = objc_retain(a5);
  v11 = objc_retain(a4);
  v12 = objc_retain(a3);
  v13 = objc_alloc(&OBJC_CLASS___DLWHTTP2H1ConnectionWrapper);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator queue](self, "queue"));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator uuid](self, "uuid"));
  v16 = -[DLWHTTP2H1ConnectionWrapper initWithStreamId:queue:uuid:](
          v13,
          "initWithStreamId:queue:uuid:",
          0xFFFFFFFFLL,
          v14,
          v15);
  objc_release(v15);
  objc_release(v14);
  -[DLWHTTP2UpstreamBase setHost:](v16, "setHost:", v10);
  objc_release(v10);
  -[DLWHTTP2UpstreamBase setPort:](v16, "setPort:", v6);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator server](self, "server"));
  -[DLWHTTP2UpstreamBase setServer:](v16, "setServer:", v17);
  objc_release(v17);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator group](self, "group"));
  -[DLWHTTP2UpstreamBase setGroup:](v16, "setGroup:", v18);
  objc_release(v18);
  -[DLWHTTP2H1ConnectionWrapper setDelegate:](v16, "setDelegate:", self);
  -[DLWHTTP2H1ConnectionWrapper adoptSocket:backend:](v16, "adoptSocket:backend:", v12, v11);
  objc_release(v11);
  objc_release(v12);
  if ( -[DLWHTTP2H1Simulator readSuspended](self, "readSuspended") )
    -[DLWHTTP2UpstreamBase suspendReading](v16, "suspendReading");
  -[DLWHTTP2H1ConnectionWrapper setIsIdle:](v16, "setIsIdle:", 1);
  v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator idleConnections](self, "idleConnections"));
  -[NSMutableArray addObject:](v19, "addObject:", v16);
  objc_release(v19);
  objc_release(v16);
}