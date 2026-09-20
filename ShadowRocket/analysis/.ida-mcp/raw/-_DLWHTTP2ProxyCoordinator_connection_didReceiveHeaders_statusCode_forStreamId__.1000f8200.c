// -[DLWHTTP2ProxyCoordinator connection:didReceiveHeaders:statusCode:forStreamId:] @ 0x1000f8200
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2ProxyCoordinator connection:didReceiveHeaders:statusCode:forStreamId:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        id a4,
        int a5,
        int a6)
{
  __int64 v6; // x24
  __int64 v7; // x22
  id v9; // x19
  NSMutableDictionary *remoteStreamIds; // x21
  NSNumber *v11; // x23
  void *v12; // x21
  DLWHTTP2ProxyResponse *v13; // x23
  DLWHTTP2ProxyCoordinatorDelegate *v14; // x0
  DLWHTTP2ProxyCoordinatorDelegate *v15; // x22

  v6 = *(_QWORD *)&a6;
  v7 = *(_QWORD *)&a5;
  v9 = objc_retain(a4);
  remoteStreamIds = self->_remoteStreamIds;
  v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v6));
  v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](remoteStreamIds, "objectForKeyedSubscript:", v11));
  objc_release(v11);
  if ( v12 )
  {
    v13 = objc_alloc_init(&OBJC_CLASS___DLWHTTP2ProxyResponse);
    -[DLWHTTP2ProxyMessage setRemoteStreamId:](v13, "setRemoteStreamId:", v6);
    -[DLWHTTP2ProxyMessage setClientStreamId:](v13, "setClientStreamId:", objc_msgSend(v12, "intValue"));
    -[DLWHTTP2ProxyMessage setRawHeaders:](v13, "setRawHeaders:", v9);
    -[DLWHTTP2ProxyResponse setStatusCode:](v13, "setStatusCode:", v7);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate"));
    v15 = v14;
    if ( v14 )
      -[DLWHTTP2ProxyCoordinatorDelegate coordinator:didReceiveResponse:](
        v14,
        "coordinator:didReceiveResponse:",
        self,
        v13);
    objc_release(v15);
    objc_release(v13);
  }
  objc_release(v12);
  objc_release(v9);
}
