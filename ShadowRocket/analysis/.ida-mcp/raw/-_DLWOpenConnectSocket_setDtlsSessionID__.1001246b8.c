// -[DLWOpenConnectSocket setDtlsSessionID:] @ 0x1001246b8 size=0x14
void __cdecl -[DLWOpenConnectSocket setDtlsSessionID:](DLWOpenConnectSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_dtlsSessionID, a3);
}