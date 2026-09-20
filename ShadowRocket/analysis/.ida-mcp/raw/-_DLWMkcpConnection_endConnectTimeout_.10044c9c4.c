// -[DLWMkcpConnection endConnectTimeout] @ 0x10044c9c4
void __cdecl -[DLWMkcpConnection endConnectTimeout](DLWMkcpConnection *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection connectTimer](self, "connectTimer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection connectTimer](self, "connectTimer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWMkcpConnection setConnectTimer:](self, "setConnectTimer:", 0);
  }
}
