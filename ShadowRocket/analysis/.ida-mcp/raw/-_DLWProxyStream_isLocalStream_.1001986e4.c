// -[DLWProxyStream isLocalStream] @ 0x1001986e4
bool __cdecl -[DLWProxyStream isLocalStream](DLWProxyStream *self, SEL a2)
{
  GCDAsyncSocket *v3; // x20
  NSString *v4; // x21
  NSString *v5; // x19
  unsigned __int8 v6; // w22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  v4 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket localHost](v3, "localHost"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  v6 = -[NSString isEqualToString:](v4, "isEqualToString:", v5);
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  return v6;
}
