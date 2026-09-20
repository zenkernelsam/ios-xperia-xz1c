// -[DLWLwipSocket .cxx_destruct] @ 0x100015170 size=0xbc
void __cdecl -[DLWLwipSocket .cxx_destruct](DLWLwipSocket *self, SEL a2)
{
  objc_storeStrong(&self->userData, 0);
  objc_storeStrong(&self->gracefulCloseRetainer, 0);
  objc_storeStrong((id *)&self->pendingCloseError, 0);
  objc_storeStrong((id *)&self->pendingTLSSettings, 0);
  objc_storeStrong((id *)&self->tlsPlainBuffer, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
  objc_storeStrong((id *)&self->readQueue, 0);
  objc_storeStrong((id *)&self->writeTimer, 0);
  objc_storeStrong((id *)&self->readTimer, 0);
  objc_storeStrong((id *)&self->connectTimer, 0);
  objc_storeStrong((id *)&self->context, 0);
  objc_storeStrong((id *)&self->socketQueue, 0);
  objc_storeStrong((id *)&self->delegateQueue, 0);
  objc_destroyWeak((id *)&self->delegate);
}