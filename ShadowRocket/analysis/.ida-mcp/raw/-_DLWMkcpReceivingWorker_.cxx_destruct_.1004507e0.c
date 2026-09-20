// -[DLWMkcpReceivingWorker .cxx_destruct] @ 0x1004507e0
void __cdecl -[DLWMkcpReceivingWorker .cxx_destruct](DLWMkcpReceivingWorker *self, SEL a2)
{
  objc_storeStrong((id *)&self->_window, 0);
  objc_storeStrong((id *)&self->_ackList, 0);
  objc_storeStrong((id *)&self->_conn, 0);
}
