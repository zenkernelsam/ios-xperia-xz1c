// -[DLWTLSBackend setEarlyData:] @ 0x1000d9460 size=0x14
void __cdecl -[DLWTLSBackend setEarlyData:](DLWTLSBackend *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_earlyData, a3);
}