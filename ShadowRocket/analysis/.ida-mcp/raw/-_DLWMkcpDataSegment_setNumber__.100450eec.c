// -[DLWMkcpDataSegment setNumber:] @ 0x100450eec
void __cdecl -[DLWMkcpDataSegment setNumber:](DLWMkcpDataSegment *self, SEL a2, unsigned int a3)
{
  *(_DWORD *)(&self->super._conv + 1) = a3;
}
