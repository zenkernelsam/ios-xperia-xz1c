// -[DLWAmneziaWGJunkGenerator appendGenerator:] @ 0x1001539c4
void __cdecl -[DLWAmneziaWGJunkGenerator appendGenerator:](DLWAmneziaWGJunkGenerator *self, SEL a2, id a3)
{
  NSMutableArray *generators; // x20
  id v5; // x21
  void *v6; // x20

  generators = self->_generators;
  v5 = objc_retain(a3);
  -[NSMutableArray addObject:](generators, "addObject:", v5);
  v6 = objc_msgSend(v5, "size");
  objc_release(v5);
  self->_packetSize += (unsigned __int64)v6;
}
