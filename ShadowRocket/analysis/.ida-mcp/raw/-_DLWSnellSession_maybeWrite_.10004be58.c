// -[DLWSnellSession maybeWrite] @ 0x10004be58 size=0x238
void __cdecl -[DLWSnellSession maybeWrite](DLWSnellSession *self, SEL a2)
{
  DLWSnellWritePacket *v3; // x20
  NSMutableArray *v4; // x20
  void *v5; // x21
  NSMutableArray *v6; // x20
  void *v7; // x21
  NSMutableArray *v8; // x20
  DLWSnellWritePacket *v9; // x21
  DLWSnellBackend *v10; // x0
  DLWSnellBackend *v11; // x22
  id v12; // x21
  DLWSnellWritePacket *v13; // x22
  __int64 v14; // x23
  DLWChainSocket *v15; // x19
  DLWNetworkUsage *v16; // x19

  if ( -[DLWMuxSession connected](self, "connected") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession currentWrite](self, "currentWrite"));
    if ( v3 )
    {
LABEL_3:
      objc_release(v3);
      return;
    }
    v4 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession writeQueue](self, "writeQueue"));
    v5 = -[NSMutableArray count](v4, "count");
    objc_release(v4);
    if ( v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession writeQueue](self, "writeQueue"));
      v7 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v6, "firstObject"));
      -[DLWSnellSession setCurrentWrite:](self, "setCurrentWrite:", v7);
      objc_release(v7);
      objc_release(v6);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession writeQueue](self, "writeQueue"));
      -[NSMutableArray removeObjectAtIndex:](v8, "removeObjectAtIndex:", 0);
      objc_release(v8);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession currentWrite](self, "currentWrite"));
      v3 = objc_retainAutoreleasedReturnValue(-[DLWSnellWritePacket data](v9, "data"));
      objc_release(v9);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession backend](self, "backend"));
      v11 = v10;
      if ( v3 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWSnellBackend backendWriteData:](v10, "backendWriteData:", v3));
        objc_release(v11);
        if ( v12 )
        {
          v13 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession currentWrite](self, "currentWrite"));
          v14 = -[DLWSnellWritePacket streamId](v13, "streamId");
LABEL_11:
          objc_release(v13);
          v15 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession remote](self, "remote"));
          -[DLWChainSocket writeData:withTimeout:tag:](v15, "writeData:withTimeout:tag:", v12, v14, -1.0);
          objc_release(v15);
          v16 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
          -[DLWNetworkUsage proxyOutBytes:](v16, "proxyOutBytes:", objc_msgSend(v12, "length"));
          objc_release(v16);
          objc_release(v12);
          goto LABEL_3;
        }
      }
      else
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWSnellBackend backendWriteFinal](v10, "backendWriteFinal"));
        objc_release(v11);
        if ( v12 )
        {
          v13 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession currentWrite](self, "currentWrite"));
          v14 = -(__int64)-[DLWSnellWritePacket streamId](v13, "streamId");
          goto LABEL_11;
        }
      }
      -[DLWSnellSession failWithReason:](self, "failWithReason:", CFSTR("encrypt failed"));
      goto LABEL_3;
    }
  }
}