// -[DLWHTTP2ProxyCoordinator connection:didReceiveData:forStreamId:endStream:] @ 0x1000f8118
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2ProxyCoordinator connection:didReceiveData:forStreamId:endStream:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        id a4,
        int a5,
        bool a6)
{
  _BOOL4 v6; // w21
  __int64 v7; // x22
  id v9; // x19
  NSMutableDictionary *remoteStreamIds; // x23
  NSNumber *v11; // x24
  void *v12; // x22
  DLWHTTP2Frame *v13; // x23

  v6 = a6;
  v7 = *(_QWORD *)&a5;
  v9 = objc_retain(a4);
  remoteStreamIds = self->_remoteStreamIds;
  v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v7));
  v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](remoteStreamIds, "objectForKeyedSubscript:", v11));
  objc_release(v11);
  if ( v12 )
  {
    v13 = objc_retainAutoreleasedReturnValue(
            +[DLWHTTP2Frame frameWithType:streamId:](
              &OBJC_CLASS___DLWHTTP2Frame,
              "frameWithType:streamId:",
              0,
              objc_msgSend(v12, "intValue")));
    -[DLWHTTP2Frame setData:](v13, "setData:", v9);
    if ( v6 )
      -[DLWHTTP2Frame setFlag:](v13, "setFlag:", 1);
    -[DLWHTTP2ProxyCoordinator sendFrameToClient:](self, "sendFrameToClient:", v13);
    objc_release(v13);
  }
  objc_release(v12);
  objc_release(v9);
}
