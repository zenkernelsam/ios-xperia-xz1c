// -[DLWMkcpConnection setSendingWorker:] @ 0x10044e98c
void __cdecl -[DLWMkcpConnection setSendingWorker:](DLWMkcpConnection *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_sendingWorker, a3);
}
