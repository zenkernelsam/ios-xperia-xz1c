// -[MMDB loadAtPath:] @ 0x100243f20
bool __cdecl -[MMDB loadAtPath:](MMDB *self, SEL a2, id a3)
{
  return -[MMDB loadAtPath:mmap:](self, "loadAtPath:mmap:", a3, 1);
}
