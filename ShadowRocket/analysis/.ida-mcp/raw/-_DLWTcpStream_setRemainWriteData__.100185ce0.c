// -[DLWTcpStream setRemainWriteData:] @ 0x100185ce0
void __cdecl -[DLWTcpStream setRemainWriteData:](DLWTcpStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_remainWriteData, a3);
}
