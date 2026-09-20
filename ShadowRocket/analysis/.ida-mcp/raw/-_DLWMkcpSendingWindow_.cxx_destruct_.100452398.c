// -[DLWMkcpSendingWindow .cxx_destruct] @ 0x100452398
void __cdecl -[DLWMkcpSendingWindow .cxx_destruct](DLWMkcpSendingWindow *self, SEL a2)
{
  objc_storeStrong(&self->_onPacketLoss, 0);
  objc_storeStrong((id *)&self->_worker, 0);
  objc_storeStrong((id *)&self->_cache, 0);
}
