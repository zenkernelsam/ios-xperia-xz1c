// -[DLWLogger .cxx_destruct] @ 0x1001579a4
void __cdecl -[DLWLogger .cxx_destruct](DLWLogger *self, SEL a2)
{
  objc_storeStrong((id *)&self->_logFilePath, 0);
  objc_storeStrong((id *)&self->_notifySource, 0);
  objc_storeStrong((id *)&self->_flushTimer, 0);
  objc_storeStrong((id *)&self->_rollingTimer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
