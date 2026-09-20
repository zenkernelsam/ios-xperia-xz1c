// -[DLWLoggingManager .cxx_destruct] @ 0x1001b38a8
void __cdecl -[DLWLoggingManager .cxx_destruct](DLWLoggingManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_type, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
