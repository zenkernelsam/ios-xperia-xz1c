// -[DLWOpenConnectSocket setKeepaliveTimer:] @ 0x100124450
void __cdecl -[DLWOpenConnectSocket setKeepaliveTimer:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_keepaliveTimer, a3);
}
