// -[DLWKcpSession hopSocket] @ 0x10016d330 size=0x108
void __cdecl -[DLWKcpSession hopSocket](DLWKcpSession *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x20
  OS_dispatch_source *v6; // x20
  int socketFD; // w0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession readSource](self, "readSource"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession readSource](self, "readSource"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWKcpSession resumeReadSource](self, "resumeReadSource");
    -[DLWKcpSession setReadSource:](self, "setReadSource:", 0);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writeSource](self, "writeSource"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writeSource](self, "writeSource"));
    dispatch_source_cancel((dispatch_source_t)v6);
    objc_release(v6);
    -[DLWKcpSession resumeWriteSource](self, "resumeWriteSource");
    -[DLWKcpSession setWriteSource:](self, "setWriteSource:", 0);
  }
  socketFD = self->socketFD;
  if ( socketFD != -1 )
  {
    close(socketFD);
    self->socketFD = -1;
  }
  if ( -[DLWKcpSession createSocket](self, "createSocket") )
  {
    -[DLWKcpSession setupReadWriteEvent](self, "setupReadWriteEvent");
    -[DLWKcpSession kcpUpdate](self, "kcpUpdate");
  }
  else
  {
    -[DLWKcpSession closeWithReason:](self, "closeWithReason:", CFSTR("hop error"));
  }
}