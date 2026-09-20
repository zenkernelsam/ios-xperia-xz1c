// -[DLWHTTP2ProxyCoordinator forwardHTTP2Response:] @ 0x1000f767c
void __cdecl -[DLWHTTP2ProxyCoordinator forwardHTTP2Response:](DLWHTTP2ProxyCoordinator *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  DLWHTTP2ProxyCoordinatorDelegate *v6; // x0
  DLWHTTP2ProxyCoordinatorDelegate *v7; // x22
  void *v8; // x23
  void *v9; // x24
  DLWHTTP2Frame *v10; // x23
  void *v11; // x24

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "toFrame"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate"));
  v7 = v6;
  if ( v6 )
    -[DLWHTTP2ProxyCoordinatorDelegate coordinator:sendFrame:toClient:](
      v6,
      "coordinator:sendFrame:toClient:",
      self,
      v5,
      1);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
  v9 = objc_msgSend(v8, "length");
  objc_release(v8);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(
            +[DLWHTTP2Frame frameWithType:streamId:](
              &OBJC_CLASS___DLWHTTP2Frame,
              "frameWithType:streamId:",
              0,
              objc_msgSend(v4, "clientStreamId")));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
    -[DLWHTTP2Frame setData:](v10, "setData:", v11);
    objc_release(v11);
    -[DLWHTTP2Frame setFlag:](v10, "setFlag:", 1);
    if ( v7 )
      -[DLWHTTP2ProxyCoordinatorDelegate coordinator:sendFrame:toClient:](
        v7,
        "coordinator:sendFrame:toClient:",
        self,
        v10,
        1);
    objc_release(v10);
  }
  objc_release(v7);
  objc_release(v5);
  objc_release(v4);
}
