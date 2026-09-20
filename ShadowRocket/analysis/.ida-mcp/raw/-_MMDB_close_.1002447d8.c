// -[MMDB close] @ 0x1002447d8
void __cdecl -[MMDB close](MMDB *self, SEL a2)
{
  MMDB_close(&self->db);
}
