// -[DLWHTTP2MitmSession connectToUpstreamHost:port:] @ 0x1000f1c20 size=0x120
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHTTP2MitmSession connectToUpstreamHost:port:](
        DLWHTTP2MitmSession *self,
        SEL a2,
        id a3,
        unsigned __int16 a4)
{
  __int64 v4; // x21
  id v6; // x20
  DLWServer *v7; // x23
  DLWHTTP2ProxyCoordinator *v8; // x0
  DLWHTTP2ProxyCoordinator *v9; // x19
  DLWServer *v10; // x23
  id v11; // x22
  id v12; // x20
  id v13; // [xsp+0h] [xbp-40h] BYREF
  id v14; // [xsp+8h] [xbp-38h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession proxyServer](self, "proxyServer"));
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession coordinator](self, "coordinator"));
  v9 = v8;
  if ( v7 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession proxyServer](self, "proxyServer"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession proxyGroup](self, "proxyGroup"));
    v14 = 0;
    -[DLWHTTP2ProxyCoordinator connectToHost:port:server:group:error:](
      v9,
      "connectToHost:port:server:group:error:",
      v6,
      v4,
      v10,
      v11,
      &v14);
    objc_release(v6);
    v12 = objc_retain(v14);
    objc_release(v11);
    objc_release(v10);
  }
  else
  {
    v13 = 0;
    -[DLWHTTP2ProxyCoordinator connectToHost:port:error:](v8, "connectToHost:port:error:", v6, v4, &v13);
    objc_release(v6);
    v12 = objc_retain(v13);
  }
  objc_release(v9);
  objc_release(v12);
}