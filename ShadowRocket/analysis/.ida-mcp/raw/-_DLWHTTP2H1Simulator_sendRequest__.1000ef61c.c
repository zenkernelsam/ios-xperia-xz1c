// -[DLWHTTP2H1Simulator sendRequest:] @ 0x1000ef61c
void __cdecl -[DLWHTTP2H1Simulator sendRequest:](DLWHTTP2H1Simulator *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x22
  NSMutableDictionary *v6; // x23
  NSNumber *v7; // x24
  void *v8; // x20
  NSError *v9; // x21
  NSError *v10; // x0
  NSDictionary *v11; // x24
  NSError *v12; // x23
  DLWHTTP2H1SimulatorDelegate *v13; // x0
  DLWHTTP2H1SimulatorDelegate *v14; // x24
  NSErrorUserInfoKey v15; // [xsp+8h] [xbp-48h] BYREF
  const __CFString *v16; // [xsp+10h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(v4, "streamId");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator connections](self, "connections"));
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v5));
  v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v7));
  objc_release(v7);
  objc_release(v6);
  if ( v8 && ((unsigned int)objc_msgSend(v8, "isConnected") & 1) != 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "toHTTP1RequestData"));
    objc_msgSend(v8, "setIsChunked:", objc_msgSend(v4, "isChunked"));
    objc_msgSend(v8, "writeData:", v9);
    if ( (unsigned int)objc_msgSend(v4, "hasFlag:", 1) )
      objc_msgSend(v8, "setIsRequestComplete:", 1);
    v10 = v9;
  }
  else
  {
    v15 = NSLocalizedDescriptionKey;
    v16 = CFSTR("Stream not connected");
    v11 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              &v16,
              &v15,
              1));
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSError errorWithDomain:code:userInfo:](
              &OBJC_CLASS___NSError,
              "errorWithDomain:code:userInfo:",
              CFSTR("DLWHTTP2H1Simulator"),
              2,
              v11));
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2H1Simulator delegate](self, "delegate"));
    v14 = v13;
    if ( v13 )
      -[DLWHTTP2H1SimulatorDelegate simulator:didCloseStreamId:error:](
        v13,
        "simulator:didCloseStreamId:error:",
        self,
        v5,
        v12);
    objc_release(v14);
    v10 = v12;
  }
  objc_release(v10);
  objc_release(v8);
  objc_release(v4);
}
