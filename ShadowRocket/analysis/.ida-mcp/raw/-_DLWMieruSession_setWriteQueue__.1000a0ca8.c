// -[DLWMieruSession setWriteQueue:] @ 0x1000a0ca8 size=0x14
void __cdecl -[DLWMieruSession setWriteQueue:](DLWMieruSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_writeQueue, a3);
}