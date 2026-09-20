// -[DLWTcpSocket setLocalUserData:] @ 0x1001615c4
void __cdecl -[DLWTcpSocket setLocalUserData:](DLWTcpSocket *self, SEL a2, id a3)
{
  objc_storeStrong(&self->_localUserData, a3);
}
