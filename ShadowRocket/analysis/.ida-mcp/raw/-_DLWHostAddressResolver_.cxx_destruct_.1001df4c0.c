// -[DLWHostAddressResolver .cxx_destruct] @ 0x1001df4c0
void __cdecl -[DLWHostAddressResolver .cxx_destruct](DLWHostAddressResolver *self, SEL a2)
{
  objc_storeStrong((id *)&self->_controlChannel, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
