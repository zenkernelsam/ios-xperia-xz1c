// -[DLWQuicSocket .cxx_destruct] @ 0x100045c58
void __cdecl -[DLWQuicSocket .cxx_destruct](DLWQuicSocket *self, SEL a2)
{
  objc_storeStrong((id *)&self->pinSHA256, 0);
  objc_storeStrong((id *)&self->obfs, 0);
  objc_storeStrong(&self->userData, 0);
  objc_storeStrong((id *)&self->readBuffer, 0);
  objc_storeStrong((id *)&self->preBuffer, 0);
  objc_storeStrong((id *)&self->currentWrite, 0);
  objc_storeStrong((id *)&self->currentRead, 0);
  objc_storeStrong((id *)&self->writeQueue, 0);
  objc_storeStrong((id *)&self->readQueue, 0);
  objc_storeStrong((id *)&self->quicTimer, 0);
  objc_storeStrong((id *)&self->writeTimer, 0);
  objc_storeStrong((id *)&self->readTimer, 0);
  objc_storeStrong((id *)&self->writeSource, 0);
  objc_storeStrong((id *)&self->readSource, 0);
  objc_storeStrong((id *)&self->connectTimer, 0);
  objc_storeStrong((id *)&self->socketQueue, 0);
  objc_storeStrong((id *)&self->peerId, 0);
  objc_storeStrong((id *)&self->delegateQueue, 0);
  objc_destroyWeak((id *)&self->delegate);
}
