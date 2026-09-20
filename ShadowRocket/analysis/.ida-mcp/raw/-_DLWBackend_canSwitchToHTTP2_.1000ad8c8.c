// -[DLWBackend canSwitchToHTTP2] @ 0x1000ad8c8 size=0xb0
bool __cdecl -[DLWBackend canSwitchToHTTP2](DLWBackend *self, SEL a2)
{
  DLWServer *v3; // x21
  unsigned int v4; // w19
  DLWServer *v5; // x21
  NSString *v6; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = -[DLWServer maybeSupportsHTTP2](v3, "maybeSupportsHTTP2");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    -[DLWServer switchToHTTP2](v5, "switchToHTTP2");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
    -[DLWBackend backendConnectWithHost:onPort:isConnect:](
      self,
      "backendConnectWithHost:onPort:isConnect:",
      v6,
      -[DLWBackend port](self, "port"),
      -[DLWBackend isConnect](self, "isConnect"));
    objc_release(v6);
  }
  return v4;
}