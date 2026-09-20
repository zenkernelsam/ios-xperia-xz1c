// -[DLWDispatchUDPSocket dealloc] @ 0x1000217b8 size=0xf4
void __cdecl -[DLWDispatchUDPSocket dealloc](DLWDispatchUDPSocket *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x20
  OS_dispatch_source *v6; // x20
  int socketFD; // w0
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket readSource](self, "readSource"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket readSource](self, "readSource"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWDispatchUDPSocket resumeReadSource](self, "resumeReadSource");
    -[DLWDispatchUDPSocket setReadSource:](self, "setReadSource:", 0);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket writeSource](self, "writeSource"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket writeSource](self, "writeSource"));
    dispatch_source_cancel((dispatch_source_t)v6);
    objc_release(v6);
    -[DLWDispatchUDPSocket resumeWriteSource](self, "resumeWriteSource");
    -[DLWDispatchUDPSocket setWriteSource:](self, "setWriteSource:", 0);
  }
  socketFD = self->socketFD;
  if ( socketFD != -1 )
  {
    close(socketFD);
    self->socketFD = -1;
  }
  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWDispatchUDPSocket;
  -[DLWDispatchUDPSocket dealloc](&v8, "dealloc");
}