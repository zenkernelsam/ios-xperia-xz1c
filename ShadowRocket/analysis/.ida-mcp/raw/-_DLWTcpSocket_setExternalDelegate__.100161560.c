// -[DLWTcpSocket setExternalDelegate:] @ 0x100161560
void __cdecl -[DLWTcpSocket setExternalDelegate:](DLWTcpSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_externalDelegate, a3);
}
