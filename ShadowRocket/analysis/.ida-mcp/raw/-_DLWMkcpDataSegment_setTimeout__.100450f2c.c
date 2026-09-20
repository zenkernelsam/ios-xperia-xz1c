// -[DLWMkcpDataSegment setTimeout:] @ 0x100450f2c
void __cdecl -[DLWMkcpDataSegment setTimeout:](DLWMkcpDataSegment *self, SEL a2, unsigned int a3)
{
  self->_sendingNext = a3;
}
