// -[DLWSSHSession setHeartbeatTimer:] @ 0x1000e9170 size=0x14
void __cdecl -[DLWSSHSession setHeartbeatTimer:](DLWSSHSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_heartbeatTimer, a3);
}