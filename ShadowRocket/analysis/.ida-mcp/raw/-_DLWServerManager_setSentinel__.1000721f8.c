// -[DLWServerManager setSentinel:] @ 0x1000721f8
void __cdecl -[DLWServerManager setSentinel:](DLWServerManager *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_sentinel, a3);
}
