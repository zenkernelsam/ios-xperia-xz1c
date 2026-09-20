// -[DLWSSHSession unsetReadWriteEvent] @ 0x1000e5ab4 size=0xd8
void __cdecl -[DLWSSHSession unsetReadWriteEvent](DLWSSHSession *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x20
  OS_dispatch_source *v6; // x20
  int socketFD; // w0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession readSource](self, "readSource"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession readSource](self, "readSource"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWSSHSession resumeReadSource](self, "resumeReadSource");
    -[DLWSSHSession setReadSource:](self, "setReadSource:", 0);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession writeSource](self, "writeSource"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession writeSource](self, "writeSource"));
    dispatch_source_cancel((dispatch_source_t)v6);
    objc_release(v6);
    -[DLWSSHSession resumeWriteSource](self, "resumeWriteSource");
    -[DLWSSHSession setWriteSource:](self, "setWriteSource:", 0);
  }
  socketFD = self->socketFD;
  if ( socketFD != -1 )
  {
    close(socketFD);
    self->socketFD = -1;
  }
}