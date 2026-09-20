// -[DLWHostRecord isScript] @ 0x100018ca4
bool __cdecl -[DLWHostRecord isScript](DLWHostRecord *self, SEL a2)
{
  return (-[DLWHostRecord type](self, "type") & 0xFFFFFFCF) == 3;
}
