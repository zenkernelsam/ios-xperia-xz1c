// -[DLWTcpSocket setFinalReleaseRetainer:] @ 0x10016161c
void __cdecl -[DLWTcpSocket setFinalReleaseRetainer:](DLWTcpSocket *self, SEL a2, id a3)
{
  objc_storeStrong(&self->_finalReleaseRetainer, a3);
}
