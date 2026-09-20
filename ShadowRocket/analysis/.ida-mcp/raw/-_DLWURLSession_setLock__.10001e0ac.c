// -[DLWURLSession setLock:] @ 0x10001e0ac size=0xc
void __cdecl -[DLWURLSession setLock:](DLWURLSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_lock, a3);
}