// -[DLWHTTP2UpstreamBase writeProxyWithData:startWriting:] @ 0x10008172c
void __cdecl -[DLWHTTP2UpstreamBase writeProxyWithData:startWriting:](
        DLWHTTP2UpstreamBase *self,
        SEL a2,
        id a3,
        bool a4)
{
  id v5; // x20
  DLWChainSocket *v6; // x19

  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
  -[DLWChainSocket writeData:withTimeout:tag:](v6, "writeData:withTimeout:tag:", v5, 0, -1.0);
  objc_release(v5);
  objc_release(v6);
}
