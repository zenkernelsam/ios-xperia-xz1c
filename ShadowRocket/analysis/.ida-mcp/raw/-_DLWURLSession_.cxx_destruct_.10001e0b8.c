// -[DLWURLSession .cxx_destruct] @ 0x10001e0b8 size=0x30
void __cdecl -[DLWURLSession .cxx_destruct](DLWURLSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_lock, 0);
  objc_storeStrong((id *)&self->_ephemeralSession, 0);
}