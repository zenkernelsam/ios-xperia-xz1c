// -[DLWHostRecord isIP] @ 0x100018c64
bool __cdecl -[DLWHostRecord isIP](DLWHostRecord *self, SEL a2)
{
  return (-[DLWHostRecord type](self, "type") & 0xCF) == 0;
}
