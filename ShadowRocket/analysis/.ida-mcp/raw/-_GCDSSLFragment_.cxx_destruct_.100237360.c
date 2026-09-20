// -[GCDSSLFragment .cxx_destruct] @ 0x100237360
void __cdecl -[GCDSSLFragment .cxx_destruct](GCDSSLFragment *self, SEL a2)
{
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
