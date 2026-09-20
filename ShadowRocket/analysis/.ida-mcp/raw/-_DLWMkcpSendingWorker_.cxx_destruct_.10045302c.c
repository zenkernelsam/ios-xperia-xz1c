// -[DLWMkcpSendingWorker .cxx_destruct] @ 0x10045302c
void __cdecl -[DLWMkcpSendingWorker .cxx_destruct](DLWMkcpSendingWorker *self, SEL a2)
{
  objc_storeStrong((id *)&self->_window, 0);
  objc_storeStrong((id *)&self->_conn, 0);
}
