// -[DLWSSHSession stopConnectTimer] @ 0x1000e6608 size=0x40
void __cdecl -[DLWSSHSession stopConnectTimer](DLWSSHSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSSHSession connectTimer](self, "connectTimer"));
  -[DLWDispatchTimer stop](v3, "stop");
  objc_release(v3);
  -[DLWSSHSession setConnectTimer:](self, "setConnectTimer:", 0);
}