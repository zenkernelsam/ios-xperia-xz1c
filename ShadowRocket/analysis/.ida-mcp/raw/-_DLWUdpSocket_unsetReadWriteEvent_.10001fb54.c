// -[DLWUdpSocket unsetReadWriteEvent] @ 0x10001fb54
void __cdecl -[DLWUdpSocket unsetReadWriteEvent](DLWUdpSocket *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x20
  OS_dispatch_source *v6; // x20
  int socketFD; // w0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket readSource](self, "readSource"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket readSource](self, "readSource"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWUdpSocket resumeReadSource](self, "resumeReadSource");
    -[DLWUdpSocket setReadSource:](self, "setReadSource:", 0);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket writeSource](self, "writeSource"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket writeSource](self, "writeSource"));
    dispatch_source_cancel((dispatch_source_t)v6);
    objc_release(v6);
    -[DLWUdpSocket resumeWriteSource](self, "resumeWriteSource");
    -[DLWUdpSocket setWriteSource:](self, "setWriteSource:", 0);
  }
  socketFD = self->socketFD;
  if ( socketFD != -1 )
  {
    close(socketFD);
    self->socketFD = -1;
  }
}
