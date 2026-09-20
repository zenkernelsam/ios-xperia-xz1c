// -[DLWSSHSession finishSocketConnect] @ 0x1000e6648 size=0x8c
void __cdecl -[DLWSSHSession finishSocketConnect](DLWSSHSession *self, SEL a2)
{
  const __CFString *v3; // x2

  -[DLWSSHSession stopConnectTimer](self, "stopConnectTimer");
  self->flags = self->flags & 0xFFFFFF9F | 0x40;
  -[DLWMuxSession setConnected:](self, "setConnected:", 1);
  if ( -[DLWSSHSession libssh_setup_session](self, "libssh_setup_session") )
  {
    if ( -[DLWSSHSession libssh_prepare_identity](self, "libssh_prepare_identity") )
    {
      -[DLWSSHSession setupReadWriteEvent](self, "setupReadWriteEvent");
      -[DLWSSHSession resumeWriteSource](self, "resumeWriteSource");
      return;
    }
    v3 = CFSTR("identity file invalid");
  }
  else
  {
    v3 = CFSTR("ssh session init error");
  }
  -[DLWSSHSession closeWithReason:](self, "closeWithReason:", v3);
}