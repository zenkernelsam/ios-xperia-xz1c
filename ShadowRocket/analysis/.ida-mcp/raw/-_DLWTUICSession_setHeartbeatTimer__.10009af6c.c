// -[DLWTUICSession setHeartbeatTimer:] @ 0x10009af6c size=0x14
void __cdecl -[DLWTUICSession setHeartbeatTimer:](DLWTUICSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_heartbeatTimer, a3);
}