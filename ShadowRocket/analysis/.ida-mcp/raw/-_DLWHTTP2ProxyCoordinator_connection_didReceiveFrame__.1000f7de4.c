// -[DLWHTTP2ProxyCoordinator connection:didReceiveFrame:] @ 0x1000f7de4
void __cdecl -[DLWHTTP2ProxyCoordinator connection:didReceiveFrame:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x19
  NSMutableDictionary *remoteStreamIds; // x21
  NSNumber *v7; // x22
  void *v8; // x21
  DLWHTTP2Frame *v9; // x22
  void *v10; // x23
  DLWHTTP2ProxyCoordinatorDelegate *v11; // x0
  DLWHTTP2ProxyCoordinatorDelegate *v12; // x23
  NSMutableDictionary *v13; // x21
  NSNumber *v14; // x22
  void *v15; // x22
  DLWHTTP2ProxyCoordinatorDelegate *v16; // x0
  unsigned __int8 v17; // w23
  void *v18; // x23

  v5 = objc_retain(a4);
  if ( (unsigned int)objc_msgSend(v5, "type") == 1 )
  {
    remoteStreamIds = self->_remoteStreamIds;
    v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v5, "streamId")));
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](remoteStreamIds, "objectForKeyedSubscript:", v7));
    objc_release(v7);
    if ( v8 )
    {
      if ( (unsigned int)objc_msgSend(v5, "isTrailer") )
      {
        v9 = objc_retainAutoreleasedReturnValue(
               +[DLWHTTP2Frame frameWithType:streamId:](
                 &OBJC_CLASS___DLWHTTP2Frame,
                 "frameWithType:streamId:",
                 1,
                 objc_msgSend(v8, "intValue")));
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "headers"));
        -[DLWHTTP2Frame setHeaders:](v9, "setHeaders:", v10);
        objc_release(v10);
        -[DLWHTTP2Frame setFlags:](v9, "setFlags:", objc_msgSend(v5, "flags"));
        -[DLWHTTP2Frame setIsTrailer:](v9, "setIsTrailer:", 1);
        v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate"));
        v12 = v11;
        if ( v11 )
          -[DLWHTTP2ProxyCoordinatorDelegate coordinator:sendFrame:toClient:](
            v11,
            "coordinator:sendFrame:toClient:",
            self,
            v9,
            1);
      }
      else
      {
        v9 = objc_retainAutoreleasedReturnValue(
               +[DLWHTTP2ProxyResponse responseWithFrame:clientStreamId:](
                 &OBJC_CLASS___DLWHTTP2ProxyResponse,
                 "responseWithFrame:clientStreamId:",
                 v5,
                 objc_msgSend(v8, "intValue")));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate"));
        v12 = v16;
        if ( v16 )
          -[DLWHTTP2ProxyCoordinatorDelegate coordinator:didReceiveResponse:](
            v16,
            "coordinator:didReceiveResponse:",
            self,
            v9);
      }
      objc_release(v12);
      goto LABEL_15;
    }
    goto LABEL_16;
  }
  if ( !(unsigned int)objc_msgSend(v5, "type") )
  {
    v13 = self->_remoteStreamIds;
    v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v5, "streamId")));
    v8 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", v14));
    objc_release(v14);
    if ( v8 )
    {
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "data"));
      if ( objc_msgSend(v15, "length") )
      {
        objc_release(v15);
      }
      else
      {
        v17 = (unsigned __int8)objc_msgSend(v5, "hasFlag:", 1);
        objc_release(v15);
        if ( (v17 & 1) == 0 )
          goto LABEL_16;
      }
      v9 = objc_retainAutoreleasedReturnValue(
             +[DLWHTTP2Frame frameWithType:streamId:](
               &OBJC_CLASS___DLWHTTP2Frame,
               "frameWithType:streamId:",
               0,
               objc_msgSend(v8, "intValue")));
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "data"));
      -[DLWHTTP2Frame setData:](v9, "setData:", v18);
      objc_release(v18);
      -[DLWHTTP2Frame setFlags:](v9, "setFlags:", objc_msgSend(v5, "flags"));
      -[DLWHTTP2ProxyCoordinator sendFrameToClient:](self, "sendFrameToClient:", v9);
LABEL_15:
      objc_release(v9);
    }
LABEL_16:
    objc_release(v8);
  }
  objc_release(v5);
}
