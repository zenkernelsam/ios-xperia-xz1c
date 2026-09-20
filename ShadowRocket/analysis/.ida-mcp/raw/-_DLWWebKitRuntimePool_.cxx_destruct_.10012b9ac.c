// -[DLWWebKitRuntimePool .cxx_destruct] @ 0x10012b9ac
void __cdecl -[DLWWebKitRuntimePool .cxx_destruct](DLWWebKitRuntimePool *self, SEL a2)
{
  objc_storeStrong((id *)&self->_cleanupTimer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->_pool, 0);
  objc_storeStrong((id *)&self->_environment, 0);
  objc_storeStrong((id *)&self->_network, 0);
  objc_storeStrong((id *)&self->_rocket, 0);
}
