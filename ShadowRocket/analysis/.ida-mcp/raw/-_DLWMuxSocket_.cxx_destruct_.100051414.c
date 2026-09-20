// -[DLWMuxSocket .cxx_destruct] @ 0x100051414
void __cdecl -[DLWMuxSocket .cxx_destruct](DLWMuxSocket *self, SEL a2)
{
  objc_storeStrong(&self->userData, 0);
  objc_storeStrong((id *)&self->datagrams, 0);
  objc_storeStrong((id *)&self->preBuffer, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
  objc_storeStrong((id *)&self->currentRead, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
  objc_storeStrong((id *)&self->readQueue, 0);
  objc_storeStrong((id *)&self->writeTimer, 0);
  objc_storeStrong((id *)&self->readTimer, 0);
  objc_storeStrong((id *)&self->connectTimer, 0);
  objc_storeStrong((id *)&self->socketQueue, 0);
  objc_storeStrong((id *)&self->delegateQueue, 0);
  objc_storeStrong((id *)&self->server, 0);
  objc_storeStrong((id *)&self->connection, 0);
  objc_destroyWeak((id *)&self->delegate);
}
