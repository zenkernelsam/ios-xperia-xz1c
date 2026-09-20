// -[DLWPacketTunnelProvider showMessage:completionHandler:] @ 0x100186b5c size=0xf4
void __cdecl -[DLWPacketTunnelProvider showMessage:completionHandler:](
        DLWPacketTunnelProvider *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  void *v9; // x22
  void *v10; // x23

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v8, "log:format:", 2, CFSTR("tunnel provider display message => %@"), v6);
    objc_release(v8);
  }
  if ( ((unsigned int)-[DLWPacketTunnelProvider reasserting](self, "reasserting") & 1) == 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider defaultPath](self, "defaultPath"));
    v10 = objc_msgSend(v9, "status");
    objc_release(v9);
    if ( v10 == (void *)1 )
      -[DLWPacketTunnelProvider showTitle:message:completionHandler:](
        self,
        "showTitle:message:completionHandler:",
        CFSTR("Shadowrocket"),
        v6,
        0);
  }
  objc_release(v7);
  objc_release(v6);
}