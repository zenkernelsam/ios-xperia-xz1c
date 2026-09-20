// -[DLWSnellSession setWriteQueue:] @ 0x10004c9f8 size=0x14
void __cdecl -[DLWSnellSession setWriteQueue:](DLWSnellSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_writeQueue, a3);
}