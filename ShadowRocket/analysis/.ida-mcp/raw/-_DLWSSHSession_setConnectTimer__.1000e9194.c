// -[DLWSSHSession setConnectTimer:] @ 0x1000e9194 size=0x14
void __cdecl -[DLWSSHSession setConnectTimer:](DLWSSHSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_connectTimer, a3);
}