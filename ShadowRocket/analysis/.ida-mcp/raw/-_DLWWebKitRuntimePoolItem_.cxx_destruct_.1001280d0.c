// -[DLWWebKitRuntimePoolItem .cxx_destruct] @ 0x1001280d0
void __cdecl -[DLWWebKitRuntimePoolItem .cxx_destruct](DLWWebKitRuntimePoolItem *self, SEL a2)
{
  objc_storeStrong((id *)&self->_message, 0);
  objc_storeStrong((id *)&self->_runtime, 0);
}
