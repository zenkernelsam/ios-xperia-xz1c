// -[DLWHTTP2ProxyCoordinator connectToHost:port:server:group:error:] @ 0x1000f6f54
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHTTP2ProxyCoordinator connectToHost:port:server:group:error:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5,
        id a6,
        id *a7)
{
  __int64 v9; // x20
  id v12; // x24
  id v13; // x21
  id v14; // x22
  DLWHTTP2UpstreamConnection *v15; // x25
  DLWHTTP2UpstreamConnection *v16; // x21
  DLWHTTP2UpstreamConnection *v17; // x21

  v9 = a4;
  v12 = objc_retain(a6);
  v13 = objc_retain(a5);
  v14 = objc_retain(a3);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
  -[DLWHTTP2UpstreamBase setServer:](v15, "setServer:", v13);
  objc_release(v13);
  objc_release(v15);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
  -[DLWHTTP2UpstreamBase setGroup:](v16, "setGroup:", v12);
  objc_release(v12);
  objc_release(v16);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator upstreamConnection](self, "upstreamConnection"));
  LOBYTE(a7) = -[DLWHTTP2UpstreamConnection connectToHost:port:error:](v17, "connectToHost:port:error:", v14, v9, a7);
  objc_release(v14);
  objc_release(v17);
  return (char)a7;
}
